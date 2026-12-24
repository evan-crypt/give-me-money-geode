#import <AVFoundation/AVFoundation.h>
#import <UIKit/UIKit.h>

#include "AdView.hpp"

@interface GMMAdView : UIView
- (instancetype)initWithFrame:(CGRect)frame path:(NSString*)path skip:(int)skip;
- (void)start;
@property(nonatomic, assign) std::function<void()> done;
@end

@implementation GMMAdView {
    AVPlayer* _player;
    NSTimer* _timer;
    UILabel* _label;
    UIButton* _skip;
    CFTimeInterval _start;
    int _wait;
    BOOL _closed;
}

+ (Class)layerClass {
    return [AVPlayerLayer class];
}

- (instancetype)initWithFrame:(CGRect)frame path:(NSString*)path skip:(int)skip {
    if (!(self = [super initWithFrame:frame])) return nil;

    _wait = skip;
    self.backgroundColor = UIColor.blackColor;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;

    _player = [AVPlayer playerWithURL:[NSURL fileURLWithPath:path]];
    auto layer = (AVPlayerLayer*)self.layer;
    layer.player = _player;
    layer.videoGravity = AVLayerVideoGravityResizeAspect;

    _label = [UILabel new];
    _label.text = @"Ad";
    _label.font = [UIFont boldSystemFontOfSize:14];
    _label.textColor = UIColor.blackColor;
    _label.textAlignment = NSTextAlignmentCenter;
    _label.backgroundColor = UIColor.systemYellowColor;
    _label.layer.cornerRadius = 4;
    _label.clipsToBounds = YES;
    _label.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:_label];

    _skip = [UIButton buttonWithType:UIButtonTypeSystem];
    _skip.enabled = NO;
    _skip.titleLabel.font = [UIFont boldSystemFontOfSize:17];
    _skip.backgroundColor = [UIColor colorWithWhite:0 alpha:0.75];
    _skip.layer.borderColor = UIColor.whiteColor.CGColor;
    _skip.layer.borderWidth = 1;
    [_skip setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    [_skip setTitleColor:UIColor.lightGrayColor forState:UIControlStateDisabled];
    [_skip addTarget:self action:@selector(finish) forControlEvents:UIControlEventTouchUpInside];
    _skip.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:_skip];

    auto safe = self.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [_label.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:16],
        [_label.topAnchor constraintEqualToAnchor:safe.topAnchor constant:16],
        [_label.widthAnchor constraintEqualToConstant:36],
        [_label.heightAnchor constraintEqualToConstant:22],
        [_skip.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-16],
        [_skip.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor constant:-24],
        [_skip.widthAnchor constraintEqualToConstant:140],
        [_skip.heightAnchor constraintEqualToConstant:44],
    ]];
    return self;
}

- (void)start {
    auto center = NSNotificationCenter.defaultCenter;
    [center addObserver:self
               selector:@selector(finish)
                   name:AVPlayerItemDidPlayToEndTimeNotification
                 object:_player.currentItem];
    [center addObserver:self
               selector:@selector(finish)
                   name:AVPlayerItemFailedToPlayToEndTimeNotification
                 object:_player.currentItem];
    [center addObserver:self
               selector:@selector(resume)
                   name:UIApplicationDidBecomeActiveNotification
                 object:nil];

    _start = CACurrentMediaTime();
    _timer = [NSTimer timerWithTimeInterval:0.2
                                     target:self
                                   selector:@selector(tick)
                                   userInfo:nil
                                    repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
    [self tick];
    [_player play];
}

- (void)resume {
    if (!_closed) [_player play];
}

- (void)tick {
    if (_player.currentItem.status == AVPlayerItemStatusFailed) {
        [self finish];
        return;
    }
    int left = _wait - (int)(CACurrentMediaTime() - _start);
    if (left > 0) {
        [_skip setTitle:[NSString stringWithFormat:@"Skip in %d", left]
               forState:UIControlStateDisabled];
    } else if (!_skip.enabled) {
        [_skip setTitle:@"Skip Ad" forState:UIControlStateNormal];
        _skip.enabled = YES;
    }
}

- (void)finish {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self finish]; });
        return;
    }
    if (_closed) return;
    _closed = YES;

    [_timer invalidate];
    [_player pause];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [self removeFromSuperview];

    auto done = std::move(_done);
    _done = nullptr;
    if (done) done();
}

// Block game touches
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {}
- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {}
- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {}
- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {}

@end

static UIView* getRoot() {
    for (UIScene* scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class]) continue;
        for (UIWindow* win in ((UIWindowScene*)scene).windows) {
            if (win.isKeyWindow) return win.rootViewController.view ?: win;
        }
    }
    return nil;
}

bool showVideo(std::string const& path, int skipTime, std::function<void()> done) {
    auto file = [NSString stringWithUTF8String:path.c_str()];
    auto root = getRoot();
    if (!root || ![NSFileManager.defaultManager fileExistsAtPath:file]) return false;

    auto view = [[GMMAdView alloc] initWithFrame:root.bounds path:file skip:skipTime];
    view.done = std::move(done);
    [root addSubview:view];
    [view start];
    return true;
}
