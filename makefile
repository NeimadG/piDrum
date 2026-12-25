
-include Def.mak


#---------------------------------  PATHS ---------------------------------------------------
OUT_DIR_DEBUG=Debug
OUT_DIR_RELEASE=Release

CFLAGS=$(CFLAGS_BASE)
LDFLAGS=$(LDFLAGS_BASE)

#si configuration DEBUG
BUILD_LOWERCASE:=$(shell echo $(BUILD) | tr '[:upper:]' '[:lower:]')
ifeq ($(BUILD_LOWERCASE),debug)
	BUILD_CONF=Debug
	CFLAGS+= $(CFLAGS_DEBUG)
	OUT_DIR=bin/$(OUT_DIR_DEBUG)
	LIBDIR+= 
else
#par defaut, configuration release
	BUILD_CONF=Release
	CFLAGS+= $(CFLAGS_RELEASE)
	OUT_DIR=bin/$(OUT_DIR_RELEASE)
	LIBDIR+= 
endif

#si configuration SIMU
BUILD_LOWERCASE:=$(shell echo $(SIMU) | tr '[:upper:]' '[:lower:]')
ifeq ($(BUILD_LOWERCASE),simu)
	CFLAGS+= -DBUILD_SIMU -DNO_SOUND -std=c++11 -Wno-terminate -Wno-deprecated-declarations -Wno-unused-parameter -Wno-deprecated-copy -Wno-class-memaccess
else
	LDFLAGS+=$(LDFLAGS_RPI)
endif

OBJ_DIR=$(OUT_DIR)/obj
EXE_PATH=$(OUT_DIR)/$(EXECUTABLE)

#recherche de tous les fichiers .cpp qui sont dans des repertoires "src_cpp"
SOURCES=$(shell find $(FWKDIR) -name "*.cpp" -print) $(shell find $(SRC_DIR) -name "*.cpp" -print) 
SOURCES_C=$(shell find $(SRC_DIR) -name "*.c" -print)
OBJECTS=$(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SOURCES)) $(patsubst %.c,$(OBJ_DIR)/%.o,$(SOURCES_C))
DEPENDS= $(OBJECTS:.o=.d) 


#---------------------------------  DIRECTIVES -----------------------------------------------

all:
	make startmsg    $(MAKEFLAGS)
	make $(EXE_PATH) $(MAKEFLAGS)
	make endmsg      $(MAKEFLAGS)

allj: startmsg $(EXE_PATH) endmsg
	
	
startmsg:
	@echo ------------------------------------
	@echo   Configuration $(BUILD_CONF)
	@echo ------------------------------------
	@mkdir -p $(OUT_DIR)

$(EXE_PATH): $(OBJECTS)
	$(CC) -o $@ $(OBJECTS) $(LIBDIR) $(LDFLAGS) 


endmsg:
	@echo ------------------------------------
	@echo   Fin build $(BUILD_CONF)
	@echo ------------------------------------

$(OBJ_DIR)/$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	@rm -f $(EXE_PATH)
	@echo $<
	@mkdir -p $(@D)
	@$(CC) -o $@ -c $< $(INCLUDES) $(CFLAGS)
	@$(CC) -MM -MT $@ -MF $(@:.o=.d) -c $< $(INCLUDES) $(CFLAGS)

$(OBJ_DIR)/$(FWKDIR)/%.o: $(FWKDIR)/%.cpp
	@rm -f $(EXE_PATH)
	@echo $<
	@mkdir -p $(@D)
	@$(CC) -o $@ -c $< $(INCLUDES) $(CFLAGS)
	@$(CC) -MM -MT $@ -MF $(@:.o=.d) -c $< $(INCLUDES) $(CFLAGS)


$(OBJ_DIR)/$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	@rm -f $(EXE_PATH)
	@echo $<
	@mkdir -p $(@D)
	$(CC_C) -o $@ -c $< $(INCLUDES) $(CFLAGS)
	$(CC_C) -MM -MT $@ -MF $(@:.o=.d) -c $< $(INCLUDES) $(CFLAGS)

-include $(DEPENDS)

.PHONY: clean mrproper cleanexe

clean:
	rm -rf bin

mrproper: clean
	rm -rf $(EXECUTABLE)
