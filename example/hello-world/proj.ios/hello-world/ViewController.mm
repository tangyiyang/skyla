//
//  ViewController.m
//  hello-world
//
//  Created by Hong Shan on 2017/9/10.
//  Copyright © 2017年 levelmax. All rights reserved.
//
#import "ViewController.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include "angle_gl.h"
#include "core/skyla_math.h"
#include "platform/gl.h"
#include "skyla_context.h"
#include "entry.h"

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif

using namespace skyla;

@interface ANGLEView : UIView
@end

@implementation ANGLEView
+ (Class)layerClass {
    return [CALayer class];
}
@end

@interface ViewController ()
{
    EGLDisplay      _eglDisplay;
    EGLContext      _eglContext;
    EGLSurface      _eglSurface;
    EGLConfig       _eglConfig;
    CADisplayLink*  _displayLink;
    CFTimeInterval  _lastTimestamp;
    entry*          _entry;
    int             _glesVersion;
    BOOL            _contextInitialized;
}

@end

@implementation ViewController

- (void)loadView
{
    self.view = [[ANGLEView alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
}

- (void)viewDidLoad
{
    [super viewDidLoad];

    NSLog(@"layer %@", self.view.layer);
    
    NSNotificationCenter *nc = [NSNotificationCenter defaultCenter];
    [nc addObserver:self selector:@selector(pauseRendering) name:UIApplicationWillResignActiveNotification object:nil];
    [nc addObserver:self selector:@selector(pauseRendering) name:UIApplicationDidEnterBackgroundNotification object:nil];
    [nc addObserver:self selector:@selector(resumeRendering) name:UIApplicationWillEnterForegroundNotification object:nil];
    [nc addObserver:self selector:@selector(resumeRendering) name:UIApplicationDidBecomeActiveNotification object:nil];

    // iOS 13+
//    [nc addObserver:self selector:@selector(pauseRendering) name:UISceneWillDeactivateNotification object:nil];
//    [nc addObserver:self selector:@selector(pauseRendering) name:UISceneDidEnterBackgroundNotification object:nil];
//    [nc addObserver:self selector:@selector(resumeRendering) name:UISceneWillEnterForegroundNotification object:nil];
//    [nc addObserver:self selector:@selector(resumeRendering) name:UISceneDidActivateNotification object:nil];

    _eglDisplay = EGL_NO_DISPLAY;
    _eglContext = EGL_NO_CONTEXT;
    _eglSurface = EGL_NO_SURFACE;
    _displayLink = nil;
    _lastTimestamp = 0;
    _glesVersion = 3;
    _contextInitialized = NO;

    self.view.multipleTouchEnabled = YES;
    self.view.contentScaleFactor = [UIScreen mainScreen].scale;

    _entry = new entry();
    self.game_context = new skyla::context(_entry);

    if (![self setupEGL]) {
        NSLog(@"[ANGLE] Failed to set up EGL");
        if (self.game_context) {
            delete self.game_context;
            self.game_context = nullptr;
        }
        if (_entry) {
            delete _entry;
            _entry = nullptr;
        }
        return;
    }

    [self updateSurface];
}

- (BOOL)prefersStatusBarHidden {
    return YES;
}

- (void)viewWillDisappear:(BOOL)animated
{
    [super viewWillDisappear:animated];
    [self pauseRendering];
}

- (void)dealloc
{
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [self stopDisplayLink];

    if (self.game_context) {
        self.game_context->shutdown();
        delete self.game_context;
        self.game_context = nullptr;
    }

    if (_entry) {
        delete _entry;
        _entry = nullptr;
    }

    [self teardownEGL];
}

- (void)viewWillAppear:(BOOL)animated
{
    [super viewWillAppear:animated];
    [self resumeRendering];
}

- (void)viewDidAppear:(BOOL)animated
{
    [super viewDidAppear:animated];
    [self resumeRendering];
}

- (BOOL)setupEGL
{
    CALayer* layer = self.view.layer;
    layer.opaque = YES;
    layer.contentsScale = self.view.contentScaleFactor;

    _eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (_eglDisplay == EGL_NO_DISPLAY) {
        NSLog(@"[ANGLE] eglGetDisplay failed (0x%04x)", eglGetError());
        return NO;
    }

    EGLint major = 0, minor = 0;
    if (!eglInitialize(_eglDisplay, &major, &minor)) {
        NSLog(@"[ANGLE] eglInitialize failed (0x%04x)", eglGetError());
        return NO;
    }

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        NSLog(@"[ANGLE] eglBindAPI failed (0x%04x)", eglGetError());
        return NO;
    }

    const EGLint configES3[] = {
        EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE,        8,
        EGL_GREEN_SIZE,      8,
        EGL_BLUE_SIZE,       8,
        EGL_ALPHA_SIZE,      8,
        EGL_DEPTH_SIZE,      24,
        EGL_STENCIL_SIZE,    8,
        EGL_NONE
    };

    EGLint numConfig = 0;
    if (!eglChooseConfig(_eglDisplay, configES3, &_eglConfig, 1, &numConfig) || numConfig < 1) {
        NSLog(@"[ANGLE] eglChooseConfig ES3 failed (0x%04x)", eglGetError());
        return NO;
    }

    const EGLint contextAttrs[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };

    _eglContext = eglCreateContext(_eglDisplay, _eglConfig, EGL_NO_CONTEXT, contextAttrs);

    if (_eglContext == EGL_NO_CONTEXT) {
        NSLog(@"[ANGLE] eglCreateContext failed (0x%04x)", eglGetError());
        return NO;
    }

    _eglSurface = eglCreateWindowSurface(_eglDisplay, _eglConfig, (__bridge EGLNativeWindowType)layer, nullptr);
    if (_eglSurface == EGL_NO_SURFACE) {
        NSLog(@"[ANGLE] eglCreateWindowSurface failed (0x%04x)", eglGetError());
        return NO;
    }

    if (!eglMakeCurrent(_eglDisplay, _eglSurface, _eglSurface, _eglContext)) {
        NSLog(@"[ANGLE] eglMakeCurrent failed (0x%04x)", eglGetError());
        return NO;
    }

    return YES;
}

- (void)teardownEGL
{
    if (_eglDisplay == EGL_NO_DISPLAY) {
        return;
    }

    eglMakeCurrent(_eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

    if (_eglSurface != EGL_NO_SURFACE) {
        eglDestroySurface(_eglDisplay, _eglSurface);
        _eglSurface = EGL_NO_SURFACE;
    }

    if (_eglContext != EGL_NO_CONTEXT) {
        eglDestroyContext(_eglDisplay, _eglContext);
        _eglContext = EGL_NO_CONTEXT;
    }

    eglTerminate(_eglDisplay);
    _eglDisplay = EGL_NO_DISPLAY;
}

- (void)viewDidLayoutSubviews
{
    [super viewDidLayoutSubviews];
    [self updateSurface];
}

- (void)updateSurface
{
    if (_eglDisplay == EGL_NO_DISPLAY) {
        return;
    }

    CALayer* layer = self.view.layer;

    if (_eglSurface != EGL_NO_SURFACE) {
        eglMakeCurrent(_eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(_eglDisplay, _eglSurface);
        _eglSurface = EGL_NO_SURFACE;
    }

    _eglSurface = eglCreateWindowSurface(_eglDisplay, _eglConfig, (__bridge EGLNativeWindowType)layer, nullptr);
    if (_eglSurface == EGL_NO_SURFACE) {
        NSLog(@"[ANGLE] eglCreateWindowSurface resize failed (0x%04x)", eglGetError());
        return;
    }

    if (!eglMakeCurrent(_eglDisplay, _eglSurface, _eglSurface, _eglContext)) {
        NSLog(@"[ANGLE] eglMakeCurrent resize failed (0x%04x)", eglGetError());
        return;
    }

    EGLint width = 0;
    EGLint height = 0;
    eglQuerySurface(_eglDisplay, _eglSurface, EGL_WIDTH, &width);
    eglQuerySurface(_eglDisplay, _eglSurface, EGL_HEIGHT, &height);

    glViewport(0, 0, width, height);

    CGFloat scale = self.view.contentScaleFactor;

    if (!_contextInitialized) {
        self.game_context->init(_glesVersion, width, height);
        self.game_context->set_content_scale_factor(scale);
        self.game_context->set_viewport_rect(rect::make(0, 0, (float)width, (float)height));
        _contextInitialized = YES;
        gl::check_extension(_glesVersion);
    } else {
        self.game_context->_window_size = size::make((float)width, (float)height);
        self.game_context->set_content_scale_factor(scale);
        self.game_context->set_logic_size((float)width, (float)height);
        self.game_context->set_viewport_rect(rect::make(0, 0, (float)width, (float)height));
    }
}

- (void)startDisplayLink
{
    if (_displayLink) {
        return;
    }

    _displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(renderFrame:)];
    if (@available(iOS 10.0, *)) {
        _displayLink.preferredFramesPerSecond = 60;
    } else {
        _displayLink.frameInterval = 1;
    }
    [_displayLink addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    _lastTimestamp = 0;
}

- (void)stopDisplayLink
{
    if (!_displayLink) {
        return;
    }
    [_displayLink invalidate];
    _displayLink = nil;
    _lastTimestamp = 0;
}

- (void)renderFrame:(CADisplayLink*)link
{
    if (!_contextInitialized || _eglSurface == EGL_NO_SURFACE) {
        return;
    }

    if (!eglMakeCurrent(_eglDisplay, _eglSurface, _eglSurface, _eglContext)) {
        NSLog(@"[ANGLE] eglMakeCurrent render failed (0x%04x)", eglGetError());
        return;
    }

    if (_lastTimestamp == 0) {
        _lastTimestamp = link.timestamp;
    }

    CFTimeInterval now = link.timestamp;
    float dt = (float)(now - _lastTimestamp);
    if (dt <= 0) {
        dt = (link.duration > 0) ? link.duration : (1.0f / 60.0f);
    }
    _lastTimestamp = now;

    self.game_context->update(dt);
    self.game_context->draw();

    if (!eglSwapBuffers(_eglDisplay, _eglSurface)) {
        EGLint error = eglGetError();
        NSLog(@"[ANGLE] eglSwapBuffers failed (0x%04x)", error);
    }
}

- (void)pauseRendering
{
    [self stopDisplayLink];
}

- (void)resumeRendering
{
    [self updateSurface];
    [self startDisplayLink];
}

#pragma mark - Touch handling

- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event
{
    if (!self.game_context) {
        return;
    }

    CGFloat scale = self.view.contentScaleFactor;
    UITouch* touch = [touches anyObject];
    CGPoint location = [touch locationInView:self.view];
    self.game_context->on_touch_begin(location.x * scale, location.y * scale);
}

- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event
{
    if (!self.game_context) {
        return;
    }

    CGFloat scale = self.view.contentScaleFactor;
    UITouch* touch = [touches anyObject];
    CGPoint location = [touch locationInView:self.view];
    self.game_context->on_touch_moved(location.x * scale, location.y * scale);
}

- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event
{
    if (!self.game_context) {
        return;
    }

    CGFloat scale = self.view.contentScaleFactor;
    UITouch* touch = [touches anyObject];
    CGPoint location = [touch locationInView:self.view];
    self.game_context->on_touch_ended(location.x * scale, location.y * scale);
}

- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event
{
    if (!self.game_context) {
        return;
    }

    CGFloat scale = self.view.contentScaleFactor;
    UITouch* touch = [touches anyObject];
    CGPoint location = [touch locationInView:self.view];
    self.game_context->on_touch_cancel(location.x * scale, location.y * scale);
}

@end
