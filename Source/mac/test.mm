#include <initializer_list>
#include <cstdio>
#include <csignal>
#include <unistd.h>
#include <execinfo.h>
static void onCrash(int reason){
 void* frames[48];
 int count=backtrace(frames,48);
 backtrace_symbols_fd(frames,count,STDERR_FILENO);
 _exit(128+reason);
}
#import <AppKit/AppKit.h>
int runTineTests();
// Drain objects retained by AppKit before the host unloads the bundle.
void withPanelPool(void (*test)(void*),void* context){
 @autoreleasepool {test(context);}
 puts("AppKit editor resources released.");
}
int main(){
 @autoreleasepool {
  setbuf(stdout,nullptr);signal(SIGSEGV,onCrash);signal(SIGBUS,onCrash);
  [NSApplication sharedApplication];puts("AppKit initialized.");
  return runTineTests();
 }
}
static NSWindow* window;
void* testParent(){
 window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,844,452)
                                           styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
 window.releasedWhenClosed=NO;
 return (__bridge_retained void*)window.contentView;
}
bool testPanel(void* raw){
 NSView* parent=(__bridge NSView*)raw;
 NSView* panel=parent.subviews.firstObject;
 if(!panel||parent.subviews.count!=1||!panel.isFlipped)return false;
 auto render=[&](){
  auto bitmap=[panel bitmapImageRepForCachingDisplayInRect:panel.bounds];
  if(!bitmap)return false;
  [panel cacheDisplayInRect:panel.bounds toBitmapImageRep:bitmap];
  NSData* png=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
  return png.length>2000&&[png writeToFile:@"Tine-mac.png" atomically:YES];
 };
 puts("Rendering panel.");if(!render())return false;
 auto click=[&](int x,int y){
  NSPoint xy=[panel convertPoint:NSMakePoint(x,y) toView:nil];
  for(auto kind:{NSEventTypeLeftMouseDown,NSEventTypeLeftMouseUp}){
   auto e=[NSEvent mouseEventWithType:kind location:xy modifierFlags:0 timestamp:0
      windowNumber:panel.window.windowNumber context:nil eventNumber:1 clickCount:1 pressure:1.0];
   if(kind==NSEventTypeLeftMouseDown)[panel mouseDown:e];else [panel mouseUp:e];
  }
 };
 puts("Clicking controls.");click(91,279);click(549,28);click(754,32);click(754,32);
 return true;
}
void removeParent(void* raw){
 NSView* parent=(__bridge_transfer NSView*)raw;
 if(parent.subviews.count)abort();
 [parent.window close];window=nil;
}
