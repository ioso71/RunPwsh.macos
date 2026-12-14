#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, RunPwshSessionState) {
    RunPwshSessionStateIdle,      // nothing started yet
    RunPwshSessionStateStarting,  // process spawned, no prompt seen yet
    RunPwshSessionStateReady,     // at a prompt, safe to type
    RunPwshSessionStateRunning,   // a command was sent, waiting for the next prompt
    RunPwshSessionStateEnded,     // process exited
};

/// What the session needs from the terminal. The panel adapts
/// RunPwshTerminalBridge to this; the tests use a fake.
@protocol RunPwshSessionTransport <NSObject>
/// Fired (main thread) each time pwsh prints a prompt (OSC 7 from our
/// `prompt` function). Only a fallback readiness signal since 4.1.0: a
/// script can replace `prompt`, and a prompt also appears between the
/// statements of one multi-line Run.
@property (nonatomic, copy, nullable) void (^onPrompt)(void);
/// Fired (main thread) when PSReadLine accepted an input line, whether a Run
/// typed it or the user typed it by hand (OSC 7710 "busy", 4.1.0).
@property (nonatomic, copy, nullable) void (^onBusy)(void);
/// Fired (main thread) when PSReadLine has been waiting for input for a
/// moment, i.e. everything typed so far has finished (PowerShell.OnIdle →
/// OSC 7710 "idle", 4.1.0). Survives a script redefining `prompt`.
@property (nonatomic, copy, nullable) void (^onIdle)(void);
/// Fired (main thread) when the process exits.
@property (nonatomic, copy, nullable) void (^onExit)(int32_t exitCode);
- (void)startWithExecutable:(NSString *)executable
                       args:(NSArray<NSString *> *)args
           currentDirectory:(nullable NSString *)currentDirectory;
- (void)typeText:(NSString *)text;
- (void)interrupt;
- (void)kill;
@end

/// One persistent interactive pwsh session. Replaces the timer-based startup
/// of 3.x: "ready" means pwsh printed a prompt, not "some time has passed".
/// Main thread only.
@interface RunPwshSession : NSObject

@property (nonatomic, readonly) RunPwshSessionState state;
/// YES while a Run request is waiting for the next prompt (the panel shows a
/// hint and keeps Stop enabled so the user can always get out of a stall).
@property (nonatomic, readonly) BOOL hasPending;
/// Called on every state change (main thread).
@property (nonatomic, copy, nullable) void (^onStateChange)(RunPwshSessionState state);

- (instancetype)initWithTransport:(id<RunPwshSessionTransport>)transport NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// The -Command argument: overrides `prompt` so that every prompt first
/// emits OSC 7 (`ESC ] 7 ; file://localhost<cwd> BEL`), and (4.1.0) hooks
/// PSReadLine's AddToHistoryHandler and the PowerShell.OnIdle event to emit
/// `ESC ] 7710 ; busy BEL` / `ESC ] 7710 ; idle BEL`.
+ (NSString *)initCommand;

/// What a Run types before its text (4.1.0): F12, which initCommand binds to
/// "empty the input line", so half-typed input is not glued to the command.
/// Only sent once the session is known to run PSReadLine.
+ (NSString *)discardLineSequence;

/// Starts pwsh in the user's home directory. No-op unless Idle or Ended.
/// Remembers `executable` so a later -runText: on an Ended session can restart.
- (void)startWithExecutable:(NSString *)executable;

/// Types `text` (line endings normalised to \r, one trailing \r). Sent now if
/// Ready; queued in a single pending slot if Starting or Running (a newer
/// request replaces an older one); starts a new session first if Idle/Ended
/// and an executable is known. Returns NO if the text is empty/whitespace or
/// nothing can be started.
- (BOOL)runText:(NSString *)text;

/// Ctrl+C. Drops any queued text. The session stays alive.
- (void)interrupt;

/// Ends the process and starts a fresh one. Exactly one new session results.
- (void)restart;

/// Ends the process without restarting (plugin shutdown).
- (void)terminate;

@end

NS_ASSUME_NONNULL_END
