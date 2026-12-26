// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>
#include <cmath>

namespace {

enum : UINT { kChoose = kWidgetCommand, kFit, kRemove };

const wchar_t kImageFilter[] = L"*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.webp;*.heic;*.tif;*.tiff";

class Picture final : public Widget {
public:
    ~Picture() override { Clear(); }

    void Load(const Ini& ini) override {
        Clear();
        path_ = ini.Get(id, L"Imagem");
        width_ = std::clamp(static_cast<float>(ini.Number(id, L"Largura", 260)), 80.f, 1600.f);
        fixedHeight_ = static_cast<float>(ini.Number(id, L"Altura", 0));
        contain_ = Lower(ini.Get(id, L"Ajuste", L"preencher")) == L"conter";
        ReadSize();
    }

    D2D1_SIZE_F Size() override {
        if (fixedHeight_ > 0) return {width_, std::clamp(fixedHeight_, 60.f, 1600.f)};
        if (imageW_ && imageH_) return {width_, std::clamp(width_ * imageH_ / imageW_, 60.f, 1600.f)};
        return {width_, width_ * 0.68f};
    }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        float radius = c.theme.radius;
        ID2D1Bitmap* bitmap = path_.empty() ? nullptr : Bitmap(c.rt, size);
        if (!bitmap) {
            c.FillRound(D2D1::RectF(0, 0, size.width, size.height), radius, c.theme.bg.a > 0 ? c.theme.bg : c.theme.surface);
            TextStyle hint;
            hint.size = 13.f;
            hint.align = Align::Center;
            hint.middle = true;
            hint.wrap = true;
            c.Text(path_.empty() ? T(L"Clique para escolher uma foto ou arraste uma até aqui", L"Click to choose a photo or drop one here")
                                 : T(L"Não foi possível abrir a imagem", L"Could not open the image"),
                   D2D1::RectF(18, 18, size.width - 18, size.height - 18), hint, c.theme.muted);
            return;
        }
        D2D1_SIZE_F img = bitmap->GetSize();
        D2D1_RECT_F area = D2D1::RectF(0, 0, size.width, size.height);
        if (contain_) {
            c.Panel(size.width, size.height);
            area = D2D1::RectF((size.width - img.width) / 2, (size.height - img.height) / 2, (size.width + img.width) / 2,
                               (size.height + img.height) / 2);
            radius = std::max(0.f, radius - 10.f);
        }
        float ox = contain_ ? area.left : (size.width - img.width) / 2, oy = contain_ ? area.top : (size.height - img.height) / 2;
#ifdef __APPLE__
        mac::FillRoundImage(c.rt, bitmap, area, radius, ox, oy);
#else
        ID2D1BitmapBrush* brush = nullptr;
        if (FAILED(c.rt->CreateBitmapBrush(bitmap, &brush))) return;
        brush->SetTransform(D2D1::Matrix3x2F::Translation(ox, oy));
        c.rt->FillRoundedRectangle(D2D1::RoundedRect(area, radius, radius), brush);
        brush->Release();
#endif
    }

    void Mouse(UINT msg, float, float) override {
        if (msg == WM_LBUTTONUP && path_.empty()) Choose();
    }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING, kChoose, T(L"Escolher foto…", L"Choose photo…"));
        AppendMenuW(m, MF_STRING | (contain_ ? 0 : MF_CHECKED), kFit, T(L"Preencher a moldura", L"Fill the frame"));
        AppendMenuW(m, MF_STRING | (path_.empty() ? MF_GRAYED : 0), kRemove, T(L"Tirar a foto", L"Remove photo"));
    }

    bool Command(UINT cmd) override {
        switch (cmd) {
        case kChoose: Choose(); return true;
        case kFit:
            contain_ = !contain_;
            app::SetOption(*this, L"Ajuste", contain_ ? L"conter" : L"preencher");
            Clear();
            return true;
        case kRemove: SetPath(L""); return true;
        }
        return false;
    }

    bool AcceptsFiles() const override { return true; }

    void Drop(const std::vector<std::wstring>& paths) override {
        if (!paths.empty()) SetPath(paths.front());
    }

    void ReleaseResources() override { SafeRelease(bitmap_); }

private:
    void Clear() {
        SafeRelease(bitmap_);
        cachedW_ = cachedH_ = 0;
    }

    void Choose() {
        std::wstring p = PickPath(hwnd, false, T(L"Imagens", L"Images"), kImageFilter);
        if (!p.empty()) SetPath(p);
    }

    void SetPath(const std::wstring& p) {
        path_ = p;
        Clear();
        imageW_ = imageH_ = 0;
        ReadSize();
        if (p.empty()) app::RemoveOption(*this, L"Imagem");
        else app::SetOption(*this, L"Imagem", p);
    }

    void ReadSize() {
        if (path_.empty()) return;
#ifdef __APPLE__
        mac::ImageSize(path_, imageW_, imageH_);
#else
        IWICImagingFactory* wic = nullptr;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        UINT w = 0, h = 0;
        if (SUCCEEDED(wic->CreateDecoderFromFilename(path_.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) &&
            SUCCEEDED(decoder->GetFrame(0, &frame)))
            frame->GetSize(&w, &h);
        imageW_ = static_cast<float>(w);
        imageH_ = static_cast<float>(h);
        SafeRelease(frame);
        SafeRelease(decoder);
        wic->Release();
#endif
    }

    ID2D1Bitmap* Bitmap(ID2D1RenderTarget* rt, D2D1_SIZE_F size) {
        if (!imageW_ || !imageH_) return nullptr;
        float px = Px();
        float s = contain_ ? std::min((size.width - 20) / imageW_, (size.height - 20) / imageH_)
                           : std::max(size.width / imageW_, size.height / imageH_);
        UINT w = std::max(1u, static_cast<UINT>(std::lround(imageW_ * s * px)));
        UINT h = std::max(1u, static_cast<UINT>(std::lround(imageH_ * s * px)));
        if (bitmap_ && w == cachedW_ && h == cachedH_) return bitmap_;
        SafeRelease(bitmap_);
#ifdef __APPLE__
        bitmap_ = mac::LoadImage(path_, w, h, px);
        cachedW_ = w;
        cachedH_ = h;
#else
        IWICImagingFactory* wic = nullptr;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICBitmapScaler* scaler = nullptr;
        IWICFormatConverter* converter = nullptr;
        if (SUCCEEDED(wic->CreateDecoderFromFilename(path_.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) &&
            SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(wic->CreateBitmapScaler(&scaler)) &&
            SUCCEEDED(scaler->Initialize(frame, w, h, WICBitmapInterpolationModeFant)) &&
            SUCCEEDED(wic->CreateFormatConverter(&converter)) &&
            SUCCEEDED(converter->Initialize(scaler, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                            WICBitmapPaletteTypeCustom))) {
            D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.f * px, 96.f * px);
            if (SUCCEEDED(rt->CreateBitmapFromWicBitmap(converter, &props, &bitmap_))) {
                cachedW_ = w;
                cachedH_ = h;
            }
        }
        SafeRelease(converter);
        SafeRelease(scaler);
        SafeRelease(frame);
        SafeRelease(decoder);
        wic->Release();
#endif
        return bitmap_;
    }

    std::wstring path_;
    ID2D1Bitmap* bitmap_ = nullptr;
    UINT cachedW_ = 0, cachedH_ = 0;
    float width_ = 260.f, fixedHeight_ = 0.f, imageW_ = 0.f, imageH_ = 0.f;
    bool contain_ = false;
};

}

std::unique_ptr<Widget> MakePicture() { return std::make_unique<Picture>(); }
