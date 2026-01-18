#include "lte.h"
#include <stdlib.h>
#include <string.h>

#include <ulog.h>

static const char* lte_cme_error[] = {
    [0] = "phone failure",
    [1] = "no connection to phone",
    [2] = "phone adapter link reserved",
    [3] = "operation not allowed",
    [4] = "operation not supported",
    [5] = "PH_SIM PIN required",
    [6] = "PH_FSIM PIN required",
    [7] = "PH_FSIM PUK required",
    [8] = "unknown",
    [9] = "unknown",
    [10] = "SIM not inserted",
    [11] = "SIM PIN required",
    [12] = "SIM PUK required",
    [13] = "SIM failure",
    [14] = "SIM busy",
    [15] = "SIM wrong",
    [16] = "incorrect password",
    [17] = "SIM PIN2 required",
    [18] = "SIM PUK2 required",
    [19] = "unknown",
    [20] = "memory full",
    [21] = "invalid index",
    [22] = "not found",
    [23] = "memory failure",
    [24] = "text string too long",
    [25] = "invalid characters in text string",
    [26] = "dial string too long",
    [27] = "invalid characters in dial string",
    [28] = "unknown",
    [29] = "unknown",
    [30] = "no network service",
    [31] = "network timeout",
    [32] = "network not allowed",
    [33] = "unknown",
    [34] = "unknown",
    [35] = "unknown",
    [36] = "unknown",
    [37] = "unknown",
    [38] = "unknown",
    [39] = "unknown",
    [40] = "network personalization PIN required",
    [41] = "network personalization PUK required",
    [42] = "network subset personalization PIN required",
    [43] = "network subset personalization PUK required",
    [44] = "service provider personalization PIN required",
    [45] = "service provider personalization PUK required",
    [46] = "corporate personalization PIN required",
    [47] = "corporate personalization PUK required",
};

static const char* lte_get_cme_error(int error_code) {
    if (error_code < 0 || error_code > 47) {
        return "unknown";
    }
    return lte_cme_error[error_code];
}

static const char* lte_get_cms_error(int error_code) {
    switch (error_code) {
        case 300: return lte_cme_error[0];
        case 301: return lte_cme_error[1];
        case 302: return lte_cme_error[2];
        case 303: return lte_cme_error[3];
        case 304: return lte_cme_error[4];
        case 305: return lte_cme_error[5];
        case 310: return lte_cme_error[10];
        case 311: return lte_cme_error[11];
        case 312: return "PH_SIM PIN required";
        case 313: return lte_cme_error[13];
        case 314: return lte_cme_error[14];
        case 315: return lte_cme_error[15];
        case 316: return lte_cme_error[12];
        case 317: return lte_cme_error[17];
        case 318: return lte_cme_error[18];
        case 320: return lte_cme_error[23];
        case 321: return lte_cme_error[21];
        case 322: return lte_cme_error[20];
        case 330: return "SMSC address unknown";
        case 331: return lte_cme_error[30];
        case 332: return lte_cme_error[31];
        case 500: return "unknown error";
        case 512: return "SIM not ready";
        case 513: return "message length exceeds";
        case 514: return "invalid request parameters";
        case 515: return "ME storage failure";
        case 517: return "invaild service failure";
        case 528: return "more message to send state error";
        case 529: return "MO SMS not allowed";
        case 531: return "ME storage full";
    }
    return "unknown";
}

static void lte_cme_handler(int argc, char* argv[], void* priv) {
    if(argc != 2) {
        ULOG_ERROR("Invalid number of arguments for LTE error handler: %d", argc);
        return;
    }

    int error_code = atoi(argv[1]);

    if(strncmp(argv[0], "CME ERROR", 10) != 0) {
        ULOG_ERROR("LTE error occurred: %s (code: %d)", lte_get_cme_error(error_code), error_code);
    } else if(strncmp(argv[0], "CMS ERROR:", 10) != 0) {
        ULOG_ERROR("LTE error occurred: %s (code: %d)", lte_get_cms_error(error_code), error_code);
    }
    // Handle specific error codes if needed
    // todo
}


int lte_error_init() {
    struct RespHandler resp_error_handler = {
        .func = lte_cme_handler,
        .priv = NULL
    };
    return lte_resp_handler_register("CME ERROR", resp_error_handler) + 
           lte_resp_handler_register("CMS ERROR", resp_error_handler);
}