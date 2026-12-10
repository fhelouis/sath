// FCP SATH - finestra dell'Audio Unit: l'host chiede la vista a questa classe (kAudioUnitProperty_CocoaUI).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>

#include "../ui/WebEditor.h"
#include "SathAU.h"

@interface FCPSathAUViewFactory : NSObject <AUCocoaUIBase>
@end

@implementation FCPSathAUViewFactory
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"FCP SATH"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size {
    void* core = nullptr;
    UInt32 sz = sizeof core;
    if (AudioUnitGetProperty(au, kSathAUPropertyCore, kAudioUnitScope_Global, 0, &core, &sz) || !core) return nil;
    // il rack si scala da solo; sotto la misura predefinita le scritte diventano troppo piccole
    double w = size.width >= kSathEditorWidth ? size.width : kSathEditorWidth;
    double h = size.height >= kSathEditorHeight ? size.height : kSathEditorHeight;
    void* v = sathCreateEditor((sath::SathCore*)core, sathUiDir(), w, h);
    return (__bridge_transfer NSView*)v;
}
@end
