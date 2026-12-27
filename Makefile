CC      := gcc
CFLAGS  := -O2 -Wall -Wextra -Wno-format-truncation -finput-charset=UTF-8 -fexec-charset=UTF-8 -D_GNU_SOURCE -Isrc

PLATFORM := posix

ifeq ($(OS),Windows_NT)
    PLATFORM := win
else
    UNAME_S := $(shell uname -s 2>/dev/null)
    ifneq (,$(findstring MINGW,$(UNAME_S)))
        PLATFORM := win
    else ifneq (,$(findstring MSYS,$(UNAME_S)))
        PLATFORM := win
    else ifneq (,$(findstring CYGWIN,$(UNAME_S)))
        PLATFORM := win
    endif
endif

COMMON_SRCS := src/main.c \
               src/auth.c \
               src/config.c \
               src/detect.c \
               src/download.c \
               src/http.c \
               src/launch.c \
               src/manifest.c \
               src/md5.c \
               src/sha1.c \
               src/tui.c \
               src/version_detail.c

ifeq ($(PLATFORM),win)
    SRCS   := $(COMMON_SRCS) src/platform_win32.c
    TARGET := voxelterm.exe
    WIN_SYS_LIBS := -lws2_32 -lwldap32 -lcrypt32 -lsecur32 -ladvapi32 -lbcrypt
else
    SRCS   := $(COMMON_SRCS) src/platform_posix.c
    TARGET := voxelterm
    WIN_SYS_LIBS :=
endif

OBJS := $(SRCS:.c=.o)

ifeq ($(STATIC),1)
    CFLAGS   += -DCURL_STATICLIB
    PKG_LIBS := $(shell pkg-config --static --libs libcurl libcjson)
else
    PKG_LIBS := $(shell pkg-config --libs libcurl libcjson)
endif

ifeq ($(PLATFORM),win)
    LIBS := $(PKG_LIBS) -lpthread -lm $(WIN_SYS_LIBS)
else
    LIBS := $(PKG_LIBS) -lpthread -lm
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
ifneq (,$(MSYSTEM))
	rm -f $(OBJS) $(TARGET)
else ifeq ($(PLATFORM),win)
	-cmd /C del /Q /F $(subst /,\,$(OBJS)) $(subst /,\,$(TARGET))
else
	rm -f $(OBJS) $(TARGET)
endif

.PHONY: all clean