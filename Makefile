DIR_Config	 = ./lib/Config
DIR_EPD		 = ./lib/e-Paper
DIR_FONTS	 = ./lib/Fonts
DIR_GUI		 = ./lib/GUI
DIR_APP      = ./app
DIR_BIN		 = ./out
DIR_INSTALL  = /opt

EPD = NULL
OBJ_C_EPD = ${DIR_EPD}/EPD_4in26.c

OBJ_C = $(wildcard ${OBJ_C_EPD} ${DIR_GUI}/*.c ${DIR_APP}/*.c ${DIR_FONTS}/*.c )
OBJ_O = $(patsubst %.c,${DIR_BIN}/%.o,$(notdir ${OBJ_C}))
RPI_DEV_C = $(wildcard $(DIR_BIN)/dev_hardware_SPI.o $(DIR_BIN)/RPI_gpiod.o $(DIR_BIN)/DEV_Config.o )
JETSON_DEV_C = $(wildcard $(DIR_BIN)/sysfs_software_spi.o $(DIR_BIN)/sysfs_gpio.o $(DIR_BIN)/DEV_Config.o )


#DEBUG = -D DEBUG

USELIB_RPI = USE_LGPIO_LIB

LIB_RPI=-Wl,--gc-sections
LIB_RPI += -llgpio -lm
DEBUG_RPI = -D $(USELIB_RPI) -D RPI

.PHONY : RPI clean

RPI:RPI_DEV RPI_epd 

TARGET = epclock
CC = gcc
MSG = -g -O -ffunction-sections -fdata-sections -Wall
CFLAGS += $(MSG) -D $(EPD)

TEST_BIN = ${DIR_BIN}/test_daemonize

RPI_epd:${OBJ_O}
	echo $(@)
	$(CC) $(CFLAGS) -D RPI $(OBJ_O) $(RPI_DEV_C) -o $(TARGET) $(LIB_RPI) $(DEBUG)
	
$(shell mkdir -p $(DIR_BIN))

${DIR_BIN}/%.o:$(DIR_APP)/%.c
	$(CC) $(CFLAGS) -c	$< -o $@ -I $(DIR_Config) -I $(DIR_GUI) -I $(DIR_EPD) $(DEBUG)
	
${DIR_BIN}/%.o:$(DIR_EPD)/%.c
	$(CC) $(CFLAGS) -c	$< -o $@ -I $(DIR_Config) $(DEBUG)

${DIR_BIN}/%.o:$(DIR_FONTS)/%.c 
	$(CC) $(CFLAGS) -c	$< -o $@ $(DEBUG)
	
${DIR_BIN}/%.o:$(DIR_GUI)/%.c
	$(CC) $(CFLAGS) -c	$< -o $@ -I $(DIR_Config) $(DEBUG)

RPI_DEV:
ifeq ($(USELIB_RPI), USE_DEV_LIB)
	$(CC) $(CFLAGS) $(DEBUG_RPI) -c	 $(DIR_Config)/dev_hardware_SPI.c -o $(DIR_BIN)/dev_hardware_SPI.o $(LIB_RPI) $(DEBUG)
	$(CC) $(CFLAGS) $(DEBUG_RPI) -c	 $(DIR_Config)/DEV_Config.c -o $(DIR_BIN)/DEV_Config.o $(LIB_RPI) $(DEBUG)
	$(CC) $(CFLAGS) $(DEBUG_RPI) -c	 $(DIR_Config)/RPI_gpiod.c -o $(DIR_BIN)/RPI_gpiod.o $(LIB_RPI) $(DEBUG)
else
	$(CC) $(CFLAGS) $(DEBUG_RPI) -c	 $(DIR_Config)/dev_hardware_SPI.c -o $(DIR_BIN)/dev_hardware_SPI.o $(LIB_RPI) $(DEBUG)
	$(CC) $(CFLAGS) $(DEBUG_RPI) -c	 $(DIR_Config)/DEV_Config.c -o $(DIR_BIN)/DEV_Config.o $(LIB_RPI) $(DEBUG)
endif
	
clean :
	rm $(DIR_BIN)/*.* 
	rm $(TARGET) 

test: $(TEST_BIN)
	$(TEST_BIN)

$(TEST_BIN): tests/daemonize_tests.c app/daemonize.c app/daemonize.h
	$(CC) $(CFLAGS) -Iapp tests/daemonize_tests.c app/daemonize.c -o $(TEST_BIN)

install :
	systemctl stop ${TARGET} || true
	cp ${TARGET} ${DIR_INSTALL}
	cp epclock.service /etc/systemd/system/epclock.service
	chown root:root ${DIR_INSTALL}/${TARGET}
	chown root:root /etc/systemd/system/epclock.service
	systemctl daemon-reload
	systemctl start ${TARGET}
