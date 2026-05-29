CC=gcc
CFLAGS=-Wall
SRC=src/SRVEasyComms.c
OUT=SRVEasyComms

ifeq ($(OS),Windows_NT)
    COPY_CMD = copy
    MKDIR_CMD = if not exist "$(DEST_PATH)" mkdir "$(DEST_PATH)"
    DEST_PATH = C:\MasterFuel\Services
    TARGET_PATH = $(DEST_PATH)\$(OUT).exe
else
    COPY_CMD = cp
    MKDIR_CMD = mkdir -p $(DEST_PATH)
    DEST_PATH = /opt/masterfuel/services
    TARGET_PATH = $(DEST_PATH)/$(OUT)
endif

CC=gcc
CFLAGS=-Wall
SRC=src/SRVEasyComms.c
OUT=SRVEasyComms.exe

# Windows-specific copy and mkdir commands
COPY_CMD = cmd /C copy /Y
MKDIR_CMD = if not exist "$(DEST_PATH)" mkdir "$(DEST_PATH)"
DEST_PATH = C:\MasterFuel\Services
TARGET_PATH = $(DEST_PATH)\$(OUT)

all: $(OUT)
	@echo ✅ Build complete.
	$(MKDIR_CMD)
	$(COPY_CMD) $(OUT) "$(TARGET_PATH)"
	@echo 🚀 Copied output to: $(TARGET_PATH)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

clean:
	@echo 🧹 Cleaning...
	-@del /Q $(OUT) 2>nul || exit 0

rebuild: clean all

run: all
	$(OUT)