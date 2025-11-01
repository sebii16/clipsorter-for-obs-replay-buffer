TARGET = clipsorter.exe
SRC_C = main.c clipsorter.c utils.c
SRC_CPP = update_checker.cpp
SRC = $(SRC_C) $(SRC_CPP)

CC = cl
CFLAGS_C = /nologo /W4 /WX /std:c11
CFLAGS_CPP = /nologo /W4 /WX /EHsc /std:c++17
BUILD_DIR = build
OUT = $(BUILD_DIR)\$(TARGET)

all: release

$(BUILD_DIR):
	if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)

debug: $(BUILD_DIR)
	$(CC) $(SRC_C) $(CFLAGS_C) /c /Od /Zi /MTd /DDEBUG /Fo$(BUILD_DIR)\ 
	$(CC) $(SRC_CPP) $(CFLAGS_CPP) /c /Od /Zi /MTd /DDEBUG /Fo$(BUILD_DIR)\ 
	link $(BUILD_DIR)\*.obj user32.lib shell32.lib winhttp.lib \
		/OUT:$(OUT) /DEBUG:FULL /PDB:$(BUILD_DIR)\$(TARGET:.exe=.pdb)

release: $(BUILD_DIR)
	$(CC) $(SRC_C) $(CFLAGS_C) /c /O1 /MT /GL /DNDEBUG /Fo$(BUILD_DIR)\ 
	$(CC) $(SRC_CPP) $(CFLAGS_CPP) /c /O1 /MT /GL /DNDEBUG /Fo$(BUILD_DIR)\ 
	link $(BUILD_DIR)\*.obj user32.lib shell32.lib winhttp.lib \
		/OUT:$(OUT) /INCREMENTAL:NO /OPT:REF /OPT:ICF /DEBUG:NONE /LTCG

gcc:
	g++ $(SRC) -std=c++17 -Wall -Wextra -Werror -O2 -DNDEBUG -s -o $(OUT) -lwinhttp -luser32 -lshell32

clean:
	if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)

