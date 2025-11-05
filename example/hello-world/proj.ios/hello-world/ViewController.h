//
//  ViewController.h
//  hello-world
//
//  Created by Hong Shan on 2017/9/10.
//  Copyright © 2017年 levelmax. All rights reserved.
//

#import <UIKit/UIKit.h>

#include "skyla.h"

@interface ViewController : UIViewController

@property (nonatomic, assign) skyla::context* game_context;

- (void)pauseRendering;
- (void)resumeRendering;

@end
