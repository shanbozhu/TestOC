//
//  AppDelegate+UniversalLink_URLSchema.h
//  TestOC
//
//  Created by Zhu,Shanbo on 2019/8/6.
//  Copyright © 2019年 DaMaiIOS. All rights reserved.
//

#import "AppDelegate.h"

NS_ASSUME_NONNULL_BEGIN

@interface AppDelegate (UniversalLink)

- (BOOL)handleOpenURL:(NSURL *)url;
- (BOOL)handleUserActivity:(NSUserActivity *)userActivity;

@end

NS_ASSUME_NONNULL_END
