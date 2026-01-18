#include <stdio.h>
#include "ulog/src/ulog.h"

#include <xizi.h>
#include <user_api.h>

#define KNRM  "\x1B[0m"
#define KRED  "\x1B[31m"
#define KGRN  "\x1B[32m"
#define KYEL  "\x1B[33m"
#define KBLU  "\x1B[34m"
#define KMAG  "\x1B[35m"
#define KCYN  "\x1B[36m"
#define KWHT  "\x1B[37m"

static void logger_lock(bool lock, void* udata) {
	int mutex_lock = *(int*)udata;
	if (lock) {
		UserMutexObtain(mutex_lock, -1);
	} else {
		UserMutexAbandon(mutex_lock);
	}
}

static void default_logger(ulog_level_t severity, const char *func, int line, const char *msg) {
    unsigned int cur_ms = CalculateTimeMsFromTick(CurrentTicksGain());
	switch(severity) {
		case ULOG_ERROR_LEVEL:
			printf("%-4u %s%s%s %s():%d: %s\n",
				cur_ms,
				KRED,
				ulog_level_name(severity),
		        KNRM,
                func,
                line,
				msg);
			break;

		case ULOG_WARNING_LEVEL:
			printf("%-4u %s%s%s %s():%d: %s\n",
                cur_ms,
				KYEL,
				ulog_level_name(severity),
		        KNRM,
                func,
                line,
				msg);
			break;

		case ULOG_INFO_LEVEL:
			printf("%-4u %s%s%s %s():%d: %s\n",
                cur_ms,
				KGRN,
				ulog_level_name(severity),
		        KNRM,
                func,
                line,
				msg);
			break;

        case ULOG_DEBUG_LEVEL:
            printf("%-4u %s%s%s %s():%d: %s\n",
                cur_ms,
                KBLU,
                ulog_level_name(severity),
                KNRM,
                func,
                line,
                msg);
            break;
		
		default:
			printf("Logger level %s not supported\n", ulog_level_name(severity));
			break;
	}
}

void logger_register_default(ulog_level_t level) {
	static int mutex_lock = -1;
	mutex_lock = UserMutexCreate();
	if (mutex_lock < 0) {
		printf("Failed to create logger mutex\n");
		return;
	}

    ULOG_INIT(logger_lock, &mutex_lock);
    ULOG_SUBSCRIBE(default_logger, level);
}