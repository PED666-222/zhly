CLIENT_ID ?= 91330109099
ifneq ($(CLIENT_ID),)
  DEFINES += -DMQTT_CONFIG_CLIENT_ID=\"$(CLIENT_ID)\"
endif

SRC_FILES := main.c logger.c mb.c data.c server.c task.c sys.c mqtt_send.c
INCDIR :=

INCDIR += JSON_Tool
SRC_FILES += $(wildcard JSON_Tool/*.c)

INCDIR += Sensor
SRC_FILES += Sensor/AD400_Sensor/ad400.c Sensor/CO2_Sensor/co2.c Sensor/Breaker_Sensor/breaker.c Sensor/Human_Sensor/human.c Sensor/Noise_Sensor/noise.c	Sensor/TempHumi_Sensor/temphumi.c  Sensor/TVOC_Sensor/tvoc.c	Sensor/Leak_Sensor/leak.c
#SRC_FILES += Sensor/Human_Sensor/human.c

INCDIR += lte
SRC_FILES += $(wildcard lte/*.c)

INCDIR += utils/inc
SRC_FILES += $(wildcard utils/*.c)
SRC_FILES += utils/tinyexpr/tinyexpr.c

INCDIR += hw
SRC_FILES += $(wildcard hw/*.c)

DEFINES += -DULOG_ENABLED
INCDIR += ulog/src
SRC_FILES += ulog/src/ulog.c

DEFINES += -DNMBS_SERVER_DISABLED
INCDIR += modbus
SRC_FILES += modbus/nanomodbus.c

CFLAGS += $(addprefix -I,$(INCDIR))

include $(KERNEL_ROOT)/compiler.mk