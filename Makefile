TARGET = ZArena3D
OBJS = main.o

INCDIR =
CFLAGS = -O2 -G0 -Wall -D__PSP__
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

LIBDIR =
LIBS = -lpspgu -lpspgum -lpspctrl -lpspdebug -lpspdisplay -lpspge -lpspvideo -lpsprtc -lm -lpspsdk -lpspkernel
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Z-Arena 3D PSP
PSP_EBOOT_ICON = NULL
PSP_EBOOT_PIC1 = NULL

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
