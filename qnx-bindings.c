/*
 * qnx-bindings.c — QNX-native module for the QuickJS QNX 8.0 port.
 *
 * Registers a JavaScript module named "qnx" (statically linked into qjs)
 * exposing three pieces of genuine QNX Neutrino functionality:
 *
 *   import * as qnx from "qnx";
 *   qnx.uname()         -> {sysname, nodename, release, version, machine}
 *   qnx.clockTime()     -> Number, milliseconds from ClockTime(CLOCK_REALTIME)
 *   qnx.channelEcho(s)  -> string, sent through a QNX channel with
 *                          MsgSend/MsgReceive/MsgReply and returned reversed
 *                          by the receiving thread (proves synchronous
 *                          QNX message passing, the microkernel core IPC)
 *
 * MIT-style terms as in QuickJS itself (see LICENSE of the port repo).
 */
#include "quickjs.h"

#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <pthread.h>
#include <sys/utsname.h>

#ifdef __QNX__
#include <sys/neutrino.h>
#endif

#define countof(x) (sizeof(x) / sizeof((x)[0]))

static JSValue js_qnx_uname(JSContext *ctx, JSValueConst this_val,
                            int argc, JSValueConst *argv)
{
    struct utsname u;
    JSValue obj;
    if (uname(&u) < 0)
        return JS_ThrowInternalError(ctx, "uname failed: %s", strerror(errno));
    obj = JS_NewObject(ctx);
    if (JS_IsException(obj))
        return obj;
    JS_SetPropertyStr(ctx, obj, "sysname", JS_NewString(ctx, u.sysname));
    JS_SetPropertyStr(ctx, obj, "nodename", JS_NewString(ctx, u.nodename));
    JS_SetPropertyStr(ctx, obj, "release", JS_NewString(ctx, u.release));
    JS_SetPropertyStr(ctx, obj, "version", JS_NewString(ctx, u.version));
    JS_SetPropertyStr(ctx, obj, "machine", JS_NewString(ctx, u.machine));
    return obj;
}

static JSValue js_qnx_clock_time(JSContext *ctx, JSValueConst this_val,
                                 int argc, JSValueConst *argv)
{
#ifdef __QNX__
    /* QNX 8.0 SDP <sys/neutrino.h>: ClockTime takes uint64 nanoseconds. */
    uint64_t ns;
    if (ClockTime(CLOCK_REALTIME, NULL, &ns) < 0)
        return JS_ThrowInternalError(ctx, "ClockTime failed: %s",
                                     strerror(errno));
    return JS_NewFloat64(ctx, (double)ns / 1e6);
#else
    return JS_ThrowInternalError(ctx, "qnx.clockTime is QNX-only");
#endif
}

#ifdef __QNX__
#define QNX_ECHO_MAX 512

typedef struct {
    int chid;
} EchoServerArgs;

/* Receiving side: one message, reversed, replied, then the thread exits. */
static void *echo_server_thread(void *opaque)
{
    EchoServerArgs *args = (EchoServerArgs *)opaque;
    char buf[QNX_ECHO_MAX];
    int rcvid;
    size_t i, n;

    rcvid = MsgReceive(args->chid, buf, sizeof(buf) - 1, NULL);
    if (rcvid < 0)
        return NULL;
    buf[sizeof(buf) - 1] = '\0';
    n = strlen(buf);
    for (i = 0; i < n / 2; i++) {
        char tmp = buf[i];
        buf[i] = buf[n - 1 - i];
        buf[n - 1 - i] = tmp;
    }
    MsgReply(rcvid, 0, buf, n + 1);
    return NULL;
}
#endif /* __QNX__ */

static JSValue js_qnx_channel_echo(JSContext *ctx, JSValueConst this_val,
                                   int argc, JSValueConst *argv)
{
#ifdef __QNX__
    const char *send_str;
    char reply[QNX_ECHO_MAX];
    EchoServerArgs args;
    pthread_t th;
    int coid, chid;
    JSValue ret;

    send_str = JS_ToCString(ctx, argv[0]);
    if (!send_str)
        return JS_EXCEPTION;
    if (strlen(send_str) >= QNX_ECHO_MAX) {
        JS_FreeCString(ctx, send_str);
        return JS_ThrowRangeError(ctx, "channelEcho: string too long (max %d)",
                                  QNX_ECHO_MAX - 1);
    }

    chid = ChannelCreate(0);
    if (chid < 0) {
        JS_FreeCString(ctx, send_str);
        return JS_ThrowInternalError(ctx, "ChannelCreate failed: %s",
                                     strerror(errno));
    }
    coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    if (coid < 0) {
        ChannelDestroy(chid);
        JS_FreeCString(ctx, send_str);
        return JS_ThrowInternalError(ctx, "ConnectAttach failed: %s",
                                     strerror(errno));
    }
    args.chid = chid;
    if (pthread_create(&th, NULL, echo_server_thread, &args) != 0) {
        ConnectDetach(coid);
        ChannelDestroy(chid);
        JS_FreeCString(ctx, send_str);
        return JS_ThrowInternalError(ctx, "pthread_create failed");
    }
    memset(reply, 0, sizeof(reply));
    if (MsgSend(coid, send_str, strlen(send_str) + 1,
                reply, sizeof(reply)) < 0) {
        ConnectDetach(coid);
        ChannelDestroy(chid);
        pthread_join(th, NULL);
        JS_FreeCString(ctx, send_str);
        return JS_ThrowInternalError(ctx, "MsgSend failed: %s",
                                     strerror(errno));
    }
    ConnectDetach(coid);
    pthread_join(th, NULL);
    ChannelDestroy(chid);

    ret = JS_NewString(ctx, reply);
    JS_FreeCString(ctx, send_str);
    return ret;
#else
    return JS_ThrowInternalError(ctx, "qnx.channelEcho is QNX-only");
#endif
}

static const JSCFunctionListEntry js_qnx_funcs[] = {
    JS_CFUNC_DEF("uname", 0, js_qnx_uname),
    JS_CFUNC_DEF("clockTime", 0, js_qnx_clock_time),
    JS_CFUNC_DEF("channelEcho", 1, js_qnx_channel_echo),
};

static int js_qnx_init(JSContext *ctx, JSModuleDef *m)
{
    return JS_SetModuleExportList(ctx, m, js_qnx_funcs,
                                  countof(js_qnx_funcs));
}

/* Same registration pattern as js_init_module_std / js_init_module_os.
   Call from JS_NewCustomContext() in qjs.c under #ifdef __QNX__. */
JSModuleDef *js_init_module_qnx(JSContext *ctx, const char *module_name)
{
    JSModuleDef *m;
    m = JS_NewCModule(ctx, module_name, js_qnx_init);
    if (!m)
        return NULL;
    JS_AddModuleExportList(ctx, m, js_qnx_funcs, countof(js_qnx_funcs));
    return m;
}
