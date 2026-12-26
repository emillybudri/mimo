// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "mac.h"

#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <objc/runtime.h>

#include <cmath>

@interface MimoEditorPanel : NSPanel
@end

@interface MimoTextView : NSTextView
@property(nonatomic) BOOL multiline;
@end

@interface MimoEditorDelegate : NSObject <NSTextViewDelegate, NSWindowDelegate>
@end

@interface MimoMenuTarget : NSObject
@property(nonatomic, copy) void (^handler)(UINT cmd);
@end

namespace {

struct EditorState {
    MimoEditorPanel* panel = nil;
    MimoTextView* view = nil;
    Widget* owner = nullptr;
    EditDone done;
    bool closing = false;
};
EditorState g_editor;

D2D1_COLOR_F Over(const D2D1_COLOR_F& top, const D2D1_COLOR_F& bottom) {
    return Mix({bottom.r, bottom.g, bottom.b, 1.f}, {top.r, top.g, top.b, 1.f}, top.a);
}

NSColor* Color(const D2D1_COLOR_F& c) { return [NSColor colorWithSRGBRed:c.r green:c.g blue:c.b alpha:c.a]; }

}

@implementation MimoEditorPanel
- (BOOL)canBecomeKeyWindow {
    return YES;
}
@end

@implementation MimoTextView

- (BOOL)performKeyEquivalent:(NSEvent*)event {
    NSEventModifierFlags flags = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
    if (!(flags & NSEventModifierFlagCommand)) return [super performKeyEquivalent:event];
    NSString* key = event.charactersIgnoringModifiers.lowercaseString;
    if ([key isEqual:@"\r"] || [key isEqual:@"\x03"]) {
        CloseEditor(EditResult::Commit);
        return YES;
    }
    // No menu bar to handle these shortcuts
    if ([key isEqual:@"x"]) [self cut:nil];
    else if ([key isEqual:@"c"]) [self copy:nil];
    else if ([key isEqual:@"v"]) [self pasteAsPlainText:nil];
    else if ([key isEqual:@"a"]) [self selectAll:nil];
    else if ([key isEqual:@"z"] && (flags & NSEventModifierFlagShift)) [self.undoManager redo];
    else if ([key isEqual:@"z"]) [self.undoManager undo];
    else return [super performKeyEquivalent:event];
    return YES;
}

- (void)keyDown:(NSEvent*)event {
    bool enter = event.keyCode == 36 || event.keyCode == 76;
    if (enter && (event.modifierFlags & NSEventModifierFlagControl)) CloseEditor(EditResult::Commit);
    else [super keyDown:event];
}

@end

@implementation MimoEditorDelegate

- (BOOL)textView:(NSTextView*)view doCommandBySelector:(SEL)command {
    bool multiline = static_cast<MimoTextView*>(view).multiline;
    if (command == @selector(cancelOperation:)) CloseEditor(EditResult::Cancel);
    else if (!multiline && command == @selector(insertNewline:)) CloseEditor(EditResult::Commit);
    else if (!multiline && command == @selector(insertTab:)) CloseEditor(EditResult::Next);
    else return NO;
    return YES;
}

- (BOOL)textView:(NSTextView*)view shouldChangeTextInRange:(NSRange)range replacementString:(NSString*)text {
    NSUInteger limit = static_cast<MimoTextView*>(view).multiline ? 8000 : 300;
    return !text.length || view.string.length - range.length + text.length <= limit;
}

- (void)windowDidResignKey:(NSNotification*)notification {
    NSWindow* window = notification.object;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (g_editor.panel == window && !window.keyWindow) CloseEditor(EditResult::Commit);
    });
}

@end

@implementation MimoMenuTarget
- (void)pick:(NSMenuItem*)item {
    UINT cmd = static_cast<UINT>(item.tag);
    void (^handler)(UINT) = self.handler;
    dispatch_async(dispatch_get_main_queue(), ^{
        handler(cmd);
    });
}
@end

void OpenEditor(Widget& w, const D2D1_RECT_F& rect, const std::wstring& text, bool multiline, float fontSize, EditDone done) {
    CloseEditor(EditResult::Commit);
    static MimoEditorDelegate* delegate = [MimoEditorDelegate new];
    NSWindow* owner = (__bridge NSWindow*)w.hwnd;
    CGFloat s = w.scale;
    NSRect frame = NSMakeRect(owner.frame.origin.x + rect.left * s, NSMaxY(owner.frame) - rect.bottom * s,
                              (rect.right - rect.left) * s, (rect.bottom - rect.top) * s);

    D2D1_COLOR_F base = w.theme.text.r + w.theme.text.g + w.theme.text.b > 1.5f ? D2D1::ColorF(0x1E1E24) : D2D1::ColorF(0xFFFFFF);
    D2D1_COLOR_F paper = Over(w.theme.surface, Over(w.theme.bg, base));

    MimoEditorPanel* panel = [[MimoEditorPanel alloc] initWithContentRect:frame
                                                                styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                                                                  backing:NSBackingStoreBuffered
                                                                    defer:NO];
    panel.releasedWhenClosed = NO;
    panel.opaque = NO;
    panel.backgroundColor = NSColor.clearColor;
    panel.hidesOnDeactivate = NO;
    panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorIgnoresCycle;
    panel.appearance = [NSAppearance appearanceNamed:base.r < 0.5f ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
    panel.delegate = delegate;
    panel.contentView.wantsLayer = YES;
    panel.contentView.layer.backgroundColor = Color(paper).CGColor;
    panel.contentView.layer.cornerRadius = 5 * s;

    NSFont* font = FontFor(w.theme.font, static_cast<float>(fontSize * s), 400, false);
    CGFloat pad = 4 * s, line = std::ceil([[NSLayoutManager new] defaultLineHeightForFont:font]);
    NSRect inner = NSInsetRect(panel.contentView.bounds, pad, multiline ? pad : std::max(0.0, (frame.size.height - line) / 2));
    NSScrollView* scroll = [[NSScrollView alloc] initWithFrame:inner];
    scroll.drawsBackground = NO;
    scroll.hasVerticalScroller = multiline;
    scroll.scrollerStyle = NSScrollerStyleOverlay;
    scroll.verticalScrollElasticity = multiline ? NSScrollElasticityAutomatic : NSScrollElasticityNone;

    MimoTextView* view = [[MimoTextView alloc] initWithFrame:NSMakeRect(0, 0, inner.size.width, inner.size.height)];
    view.multiline = multiline;
    view.delegate = delegate;
    view.richText = NO;
    view.allowsUndo = YES;
    view.drawsBackground = NO;
    view.automaticQuoteSubstitutionEnabled = NO;
    view.automaticDashSubstitutionEnabled = NO;
    view.font = font;
    view.textColor = Color(w.theme.text);
    view.insertionPointColor = Color(w.theme.accent);
    view.textContainerInset = NSZeroSize;
    view.textContainer.lineFragmentPadding = 0;
    view.minSize = inner.size;
    view.maxSize = NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX);
    view.verticallyResizable = YES;
    if (!multiline) {
        view.horizontallyResizable = YES;
        view.textContainer.widthTracksTextView = NO;
        view.textContainer.size = NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX);
    }
    view.string = Ns(text);
    scroll.documentView = view;
    [panel.contentView addSubview:scroll];

    g_editor.panel = panel;
    g_editor.view = view;
    g_editor.owner = &w;
    g_editor.done = std::move(done);
    [panel makeKeyAndOrderFront:nil];
    [panel orderFrontRegardless];
    [panel makeFirstResponder:view];
    if (multiline) {
        view.selectedRange = NSMakeRange(view.string.length, 0);
        [view scrollRangeToVisible:view.selectedRange];
    } else {
        [view selectAll:nil];
    }
}

void CloseEditor(EditResult result) {
    if (!g_editor.panel || g_editor.closing) return;
    g_editor.closing = true;
    NSString* text = [g_editor.view.string stringByReplacingOccurrencesOfString:@"\r\n" withString:@"\n"];
    text = [text stringByReplacingOccurrencesOfString:@"\r" withString:@"\n"];
    if (!g_editor.view.multiline) text = [text stringByReplacingOccurrencesOfString:@"\n" withString:@" "];
    MimoEditorPanel* panel = g_editor.panel;
    EditDone done = std::move(g_editor.done);
    g_editor.panel = nil;
    g_editor.view = nil;
    g_editor.owner = nullptr;
    g_editor.done = nullptr;
    panel.delegate = nil;
    [panel orderOut:nil];
    [panel close];
    g_editor.closing = false;
    if (done) done(result, Wide(text));
}

bool Editing(const Widget& w) { return g_editor.owner == &w; }

bool CopyToClipboard(HWND, const std::wstring& text) {
    NSPasteboard* board = NSPasteboard.generalPasteboard;
    [board clearContents];
    return [board setString:Ns(text) forType:NSPasteboardTypeString];
}

std::wstring PickPath(HWND, bool folder, const wchar_t* filterName, const wchar_t*) {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = !folder;
    panel.canChooseDirectories = folder;
    if (!folder && filterName) panel.allowedContentTypes = @[ UTTypeImage ];
    [NSApp activateIgnoringOtherApps:YES];
    return [panel runModal] == NSModalResponseOK ? Wide(panel.URL.path) : std::wstring();
}

HMENU CreatePopupMenu() {
    NSMenu* menu = [NSMenu new];
    menu.autoenablesItems = NO;
    return const_cast<void*>(CFBridgingRetain(menu));
}

void AppendMenuW(HMENU handle, UINT flags, UINT_PTR id, const wchar_t* text) {
    NSMenu* menu = (__bridge NSMenu*)handle;
    if (flags & MF_SEPARATOR) {
        [menu addItem:NSMenuItem.separatorItem];
        return;
    }
    NSMenuItem* item = [[NSMenuItem alloc] initWithTitle:Ns(text) action:nil keyEquivalent:@""];
    item.enabled = !(flags & MF_GRAYED);
    item.state = flags & MF_CHECKED ? NSControlStateValueOn : NSControlStateValueOff;
    if (flags & MF_POPUP) item.submenu = CFBridgingRelease(reinterpret_cast<CFTypeRef>(id));
    else item.tag = static_cast<NSInteger>(id);
    [menu addItem:item];
}

void SetMenuHandler(NSMenu* menu, void (^handler)(UINT cmd)) {
    MimoMenuTarget* target = [MimoMenuTarget new];
    target.handler = handler;
    for (NSMenuItem* item in menu.itemArray) {
        if (item.submenu) {
            SetMenuHandler(item.submenu, handler);
        } else if (!item.separatorItem) {
            item.target = target;
            item.action = @selector(pick:);
        }
    }
    static char key;  // NSMenuItem.target is weak
    objc_setAssociatedObject(menu, &key, target, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

int MessageBoxW(HWND, const wchar_t* text, const wchar_t* title, UINT flags) {
    NSAlert* alert = [NSAlert new];
    alert.messageText = Ns(title);
    alert.informativeText = Ns(text);
    alert.alertStyle = (flags & 0xF0) == MB_ICONQUESTION ? NSAlertStyleInformational : NSAlertStyleWarning;
    [NSApp activateIgnoringOtherApps:YES];
    if (!(flags & MB_YESNO)) {
        [alert runModal];
        return IDOK;
    }
    NSButton* yes = [alert addButtonWithTitle:Ns(T(L"Sim", L"Yes"))];
    NSButton* no = [alert addButtonWithTitle:Ns(T(L"Não", L"No"))];
    if (flags & MB_DEFBUTTON2) {
        yes.keyEquivalent = @"";
        no.keyEquivalent = @"\r";
    }
    return [alert runModal] == NSAlertFirstButtonReturn ? IDYES : IDNO;
}
