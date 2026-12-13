#import <AppKit/AppKit.h>
#include <cwchar>
#include "surface.h"
#include "../palette.h"

static CGContextRef context(){return NSGraphicsContext.currentContext.CGContext;}
static NSColor* color(unsigned c){
 return [NSColor colorWithSRGBRed:((c>>16)&255)/255.0 green:((c>>8)&255)/255.0
                             blue:(c&255)/255.0 alpha:(c>>24)/255.0];
}
void rectangle(int x,int y,int w,int h,unsigned c){
 auto dc=context();
 CGContextSetRGBFillColor(dc,((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.,(c>>24)/255.);
 CGContextFillRect(dc,CGRectMake(x,y,w,h));
}
void segment(int x,int y,int x2,int y2,unsigned c,float width){
 auto dc=context();[color(c) setStroke];CGContextSetLineWidth(dc,width);
 CGContextBeginPath(dc);CGContextMoveToPoint(dc,x,y);CGContextAddLineToPoint(dc,x2,y2);CGContextStrokePath(dc);
}
void arc(int x,int y,int w,int h,double start,double extent,unsigned c,float width){
 auto dc=context();[color(c) setStroke];CGContextSetLineWidth(dc,width);
 constexpr double rad=3.141592653589793/180.;
 CGContextBeginPath(dc);
 CGContextAddArc(dc,x+w*.5,y+h*.5,w*.5,start*rad,(start+extent)*rad,extent<0);
 CGContextStrokePath(dc);
}
void lettering(int x,int y,int w,int h,const wchar_t* str,float size,unsigned c,int align,bool mono){
 NSString* text=[[NSString alloc] initWithBytes:str length:wcslen(str)*sizeof(wchar_t)
                                      encoding:NSUTF32LittleEndianStringEncoding];
 if(!text)return;
 NSFont* font=mono?[NSFont monospacedSystemFontOfSize:size weight:NSFontWeightRegular]:
   [NSFont fontWithName:@"AvenirNext-Medium" size:size];
 if(!font)font=[NSFont systemFontOfSize:size];
 NSDictionary* attributes=@{NSFontAttributeName:font,NSForegroundColorAttributeName:color(c)};
 NSSize bounds=[text sizeWithAttributes:attributes];
 if(bounds.width>w&&w>0){
  font=[NSFontManager.sharedFontManager convertFont:font toSize:size*w/bounds.width];
  attributes=@{NSFontAttributeName:font,NSForegroundColorAttributeName:color(c)};
  bounds=[text sizeWithAttributes:attributes];
 }
 [text drawAtPoint:NSMakePoint(x+(w-bounds.width)*align*.5,y+(h-bounds.height)*.5) withAttributes:attributes];
}

@interface TineAudio120Panel : NSView
@property(nonatomic,assign) TineSurface* owner;
@property(nonatomic,strong) NSTimer* redraw;
@property(nonatomic,strong) NSTrackingArea* tracking;
@end
@implementation TineAudio120Panel
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
-(void)updateTrackingAreas{
 [super updateTrackingAreas];
 if(self.tracking)[self removeTrackingArea:self.tracking];
 self.tracking=[[NSTrackingArea alloc] initWithRect:NSZeroRect
  options:NSTrackingMouseMoved|NSTrackingMouseEnteredAndExited|NSTrackingActiveInKeyWindow|NSTrackingInVisibleRect
  owner:self userInfo:nil];
 [self addTrackingArea:self.tracking];
}
-(void)drawRect:(NSRect)dirty{
 @autoreleasepool {
 if(!self.owner)return;
 auto dc=context();
 CGContextSaveGState(dc);CGContextScaleCTM(dc,self.bounds.size.width/Width,self.bounds.size.height/Height);
 self.owner->render();
 CGContextRestoreGState(dc);
 }
}
-(void)sendEvent:(NSEvent*)event kind:(int)kind{
 if(!self.owner||NSIsEmptyRect(self.bounds))return;
 NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];
 self.owner->pointer(kind,int(p.x*Width/self.bounds.size.width),int(p.y*Height/self.bounds.size.height),
                     (event.modifierFlags&NSEventModifierFlagShift)!=0);
 self.needsDisplay=YES;
}
-(void)mouseDown:(NSEvent*)e{[self sendEvent:e kind:e.clickCount>1?DoublePress:Press];}
-(void)mouseUp:(NSEvent*)e{[self sendEvent:e kind:Release];}
-(void)mouseDragged:(NSEvent*)e{[self sendEvent:e kind:Drag];}
-(void)mouseMoved:(NSEvent*)e{[self sendEvent:e kind:Hover];}
-(void)mouseExited:(NSEvent*)e{[self sendEvent:e kind:Leave];}
-(void)choose:(NSMenuItem*)item{
 if(self.owner)self.owner->selected(item.tag>=100,int(item.tag%100));
 self.needsDisplay=YES;
}
@end
void* attachPanel(TineSurface* owner,void* parent,int w,int h){
 @autoreleasepool {
  if(![NSThread isMainThread])return nullptr;
  NSView* host=(__bridge NSView*)parent;
  TineAudio120Panel* view=[[TineAudio120Panel alloc] initWithFrame:NSMakeRect(0,0,w,h)];
  view.owner=owner;
  [host addSubview:view];
  __weak TineAudio120Panel* weak=view;
  view.redraw=[NSTimer scheduledTimerWithTimeInterval:.04 repeats:YES block:^(NSTimer* timer){
   TineAudio120Panel* current=weak;
   if(current.window&&!current.hiddenOrHasHiddenAncestor)current.needsDisplay=YES;
  }];
  return (__bridge_retained void*)view;
 }
}
void detachPanel(void* raw){
 @autoreleasepool {
 TineAudio120Panel* view=(__bridge_transfer TineAudio120Panel*)raw;
 view.owner=nullptr;[view.redraw invalidate];view.redraw=nil;
 [view removeFromSuperview];
 }
}
void sizePanel(void* raw,int w,int h){
 [(__bridge TineAudio120Panel*)raw setFrameSize:NSMakeSize(w,h)];
}
void showList(void* raw,bool key,const char* const* titles,const int* order,int count,int selected){
 @autoreleasepool {
 TineAudio120Panel* view=(__bridge TineAudio120Panel*)raw;
 NSMenu* menu=[[NSMenu alloc] initWithTitle:key?@"Key":@"Scale"];
 menu.autoenablesItems=NO;
 for(int j=0;j<count+(!key);++j){
  if(j==count)[menu addItem:NSMenuItem.separatorItem];
  int i=order&&j<count?order[j]:j;
  NSString* title=i==count?@"Custom":[NSString stringWithUTF8String:titles[i]];
  NSMenuItem* item=[[NSMenuItem alloc] initWithTitle:title action:@selector(choose:) keyEquivalent:@""];
  item.target=view;item.tag=i+(key?100:0);
  if(i==selected)item.state=NSControlStateValueOn;
  [menu addItem:item];
 }
 [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint((key?30:148)*view.bounds.size.width/Width,
                                                            173*view.bounds.size.height/Height) inView:view];
}
}
