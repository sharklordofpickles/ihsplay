#include "error_messages.h"

const char *authorization_result_str(IHS_AuthorizationResult result) {
    switch (result) {
        case IHS_AuthorizationDenied:
            return "Host denied authorization";
        case IHS_AuthorizationNotLoggedIn:
            return "Not logged in";
        case IHS_AuthorizationOffline:
            return "Host is offline";
        case IHS_AuthorizationBusy:
            return "Host is busy";
        case IHS_AuthorizationInProgress:
            return "Authorization already in progress";
        case IHS_AuthorizationTimedOut:
            return "Authorization timed out";
        case IHS_AuthorizationFailed:
            return "Authorization failed (check the PIN and host settings)";
        case IHS_AuthorizationCanceled:
            return "Authorization cancelled";
        default:
            return "Unknown error";
    }
}

const char *streaming_result_str(IHS_StreamingResult result) {
    switch (result) {
        case IHS_StreamingUnauthorized: {
            return "Unauthorized";
        }
        case IHS_StreamingScreenLocked: {
            return "Screen is locked";
        }
        case IHS_StreamingFailed: {
            return "Host failed to start streaming";
        }
        case IHS_StreamingBusy: {
            return "Host is busy";
        }
        case IHS_StreamingInProgress: {
            return "Streaming is already in progress";
        }
        case IHS_StreamingCanceled: {
            return "Streaming cancelled";
        }
        case IHS_StreamingDriversNotInstalled: {
            return "Host is missing the required drivers";
        }
        case IHS_StreamingDisabled: {
            return "Remote Play is disabled on the host";
        }
        case IHS_StreamingBroadcastingActive: {
            return "Broadcasting is active on the host";
        }
        case IHS_StreamingVRActive: {
            return "VR is active on the host";
        }
        case IHS_StreamingPINRequired: {
            return "PIN is not supported";
        }
        case IHS_StreamingTransportUnavailable: {
            return "Transport unavailable";
        }
        case IHS_StreamingInvisible: {
            return "Host is not visible";
        }
        case IHS_StreamingGameLaunchFailed: {
            return "Game launch failed";
        }
        case IHS_StreamingTimeout: {
            return "Request timed out";
        }
        default: {
            return "Unknown error";
        }
    }
}
