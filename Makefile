#---------------------------------------------------------------------------------
# Carte Siciliane (Scopa & Briscola) - Game Boy Advance
# Toolchain: devkitPro / devkitARM   ->   make
#---------------------------------------------------------------------------------
TARGET   := carte_siciliane
BUILD    := build
SOURCES  := src src/gfx

# Titolo/codici header ROM (gbafix)
ROM_TITLE := CARTESICILIA
ROM_CODE  := CSCI
ROM_MAKER := 01

ifeq ($(strip $(PREFIX)),)
  ifeq ($(strip $(DEVKITARM)),)
    $(error DEVKITARM non impostato. Esegui: export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM)
  endif
  PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
endif

CXX      := $(PREFIX)g++
OBJCOPY  := $(PREFIX)objcopy
GBAFIX   ?= $(DEVKITPRO)/tools/bin/gbafix

ARCH     := -mthumb -mthumb-interwork -mcpu=arm7tdmi -mtune=arm7tdmi
CXXFLAGS := -O2 -std=c++17 -Wall -Wextra -Wno-unused-parameter \
            -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit \
            -ffunction-sections -fdata-sections $(ARCH) -MMD -MP
LDFLAGS  := $(ARCH) -specs=gba.specs -Wl,--gc-sections -Wl,-Map,$(BUILD)/$(TARGET).map $(EXTRA_LDFLAGS)

SRCS     := $(foreach d,$(SOURCES),$(wildcard $(d)/*.cpp))
OBJS     := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))
DEPS     := $(OBJS:.o=.d)

.PHONY: all clean assets run test

all: $(TARGET).gba

$(TARGET).gba: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	@if [ -x "$(GBAFIX)" ]; then "$(GBAFIX)" $@ -t$(ROM_TITLE) -c$(ROM_CODE) -m$(ROM_MAKER); \
	 else echo "(gbafix non trovato: header non corretto, ok per gli emulatori)"; fi
	@echo "==> $@ pronta"

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CXX) $(LDFLAGS) $^ -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rigenera la grafica (src/gfx/assets.cpp + anteprime PNG)
assets:
	python3 tools/gen_assets.py

# Avvia nell'emulatore mGBA (macOS: brew install --cask mgba)
run: $(TARGET).gba
	open -a mGBA $(TARGET).gba 2>/dev/null || mgba-qt $(TARGET).gba

# Test della logica (IA contro IA) sul Mac, con il compilatore di sistema
test:
	c++ -std=c++17 -O2 -Isrc tests/logic_test.cpp src/scopa.cpp src/briscola.cpp -o $(BUILD)/logic_test 2>/dev/null || \
	  (mkdir -p $(BUILD) && c++ -std=c++17 -O2 -Isrc tests/logic_test.cpp src/scopa.cpp src/briscola.cpp -o $(BUILD)/logic_test)
	./$(BUILD)/logic_test

clean:
	rm -rf $(BUILD) $(TARGET).gba

-include $(DEPS)
