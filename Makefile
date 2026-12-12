# ==========================================
# 1. การตั้งค่าชื่อโปรเจกต์และไฟล์ (เปลี่ยนแค่ตรงนี้เวลาขึ้นโปรเจกต์ใหม่)
# ==========================================
TARGET    = Main
SRCS      = $(wildcard *.cpp)
HDRS      = $(wildcard *.hpp)
OBJS      = $(SRCS:.cpp=.o)
LD_SCRIPT = linker.ld

# ==========================================
# 2. การตั้งค่า เครื่องมือ และ Flags
# ==========================================
CXX       = arm-none-eabi-g++
OBJCOPY   = arm-none-eabi-objcopy
SIZE      = arm-none-eabi-size

# แยก Flag ของชิปไว้ที่เดียว (เปลี่ยนเบอร์ชิปในอนาคตแก้แค่บรรทัดนี้)
MCU_FLAGS = -mcpu=cortex-m3 -mthumb

CXXFLAGS  = $(MCU_FLAGS) -Wall -O0 -g -std=c++14 \
            -fno-exceptions -fno-rtti \
            -ffunction-sections -fdata-sections

# ใส่ MCU_FLAGS ใน LDFLAGS ด้วย เพื่อให้ดึง libgcc ตรงรุ่น Cortex-M3
LDFLAGS   = $(MCU_FLAGS) -T $(LD_SCRIPT) -nostdlib -Wl,--gc-sections
LIBS      = -lgcc

# ==========================================
# 3. ขั้นตอนการบิลด์ (Build Rules)
# ==========================================
.PHONY: all clean

all: $(TARGET).bin

# แปลงไฟล์ .cpp เป็น .o (จะคอมไพล์ใหม่ให้อัตโนมัติถ้าแก้ .hpp ด้วย)
%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# นำ .o มารวมร่างเป็น .elf (ต้องวาง $(LIBS) ไว้ท้ายสุดหลัง $(OBJS))
$(TARGET).elf: $(OBJS) $(LD_SCRIPT)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@ $(LIBS)
	$(SIZE) $@

# สกัด .elf เป็น .bin
$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	del /q /f *.o *.elf *.bin 2>nul || true