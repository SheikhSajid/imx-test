# HDMI CEC Test Programs - Build Instructions

This directory contains HDMI CEC test programs for i.MX6 platforms with HDMI-CEC support.

## Programs

- **mxc_cec_test** - Original CEC test program (sends version query and standby commands)
- **mxc_cec_wake** - CEC wake program (sends power-on/wake commands to TV)

## Requirements

### Hardware Requirements
- i.MX6 platform (Quad, Dual, Solo, DualLite)
- HDMI connection to CEC-capable display/TV
- MXC HDMI CEC device (`/dev/mxc_hdmi_cec`)

### Software Requirements
- ARM GCC cross-compiler or native ARM compilation environment
- Linux kernel with MXC HDMI CEC driver support
- Root access (for CEC device access)

### Supported SoCs
- i.MX6Q (Quad)
- i.MX6QP (Quad Plus)
- i.MX6DL (Dual Lite)

## Build Instructions

### Method 1: Individual Compilation

```bash
# Navigate to the CEC test directory
cd test/mxc_cec_test

# Compile the original CEC test program
gcc -I. -I../../include mxc_cec_test.c hdmi-cec.c test_utils.c -o mxc_cec_test

# Compile the CEC wake program
gcc -I. -I../../include mxc_cec_wake.c hdmi-cec.c test_utils.c -o mxc_cec_wake
```

### Method 2: Using Project Build System

```bash
# From the project root directory
PLATFORM=IMX6Q make
```

Note: The main build system may require the missing `hdmi-cec.h` header to be present.

## File Structure

```
mxc_cec_test/
├── BUILD.md              # This file
├── mxc_cec_test.c        # Original CEC test program
├── mxc_cec_wake.c        # CEC wake program
├── hdmi-cec.h            # CEC header definitions
├── hdmi-cec.c            # CEC implementation for MXC
├── test_utils.c          # Test utility functions
├── cec.h                 # Standard CEC definitions
├── cec-funcs.h           # CEC function definitions
└── README                # Original README
```

## Generated Files

After compilation, you'll have:
- `mxc_cec_test` - CEC test executable
- `mxc_cec_wake` - CEC wake executable

## Usage

### Prerequisites

1. **Check CEC device exists:**
   ```bash
   ls -la /dev/mxc_hdmi_cec
   ```

2. **Ensure proper permissions:**
   ```bash
   sudo chmod 666 /dev/mxc_hdmi_cec
   ```

3. **Verify HDMI connection** to CEC-capable TV/display

### Running the Programs

#### CEC Test Program
```bash
# Run basic CEC test (version query and standby)
./mxc_cec_test
```

#### CEC Wake Program
```bash
# Run CEC wake program (power on TV)
./mxc_cec_wake
```

### Expected Output

#### mxc_cec_test Output:
```
---- Running < ./mxc_cec_test > test ----
HDMI CEC: MXC HDMI CEC device opened successfully (fd=3)
HDMI CEC: Device started successfully
  Try to get CEC Version !
HDMI CEC: Message (2 bytes): [40 9f]
HDMI CEC: Message sent successfully (2 bytes)
---------------->  Send Standby to TV  <-------------------------
HDMI CEC: Message (2 bytes): [40 36]
HDMI CEC: Message sent successfully (2 bytes)
```

#### mxc_cec_wake Output:
```
---- Running < ./mxc_cec_wake > test ----
=== HDMI CEC TV Wake/Power-On Test ===
HDMI CEC: MXC HDMI CEC device opened successfully (fd=3)
--- Sending Image View On command ---
HDMI CEC: Message (2 bytes): [40 04]
HDMI CEC: Message sent successfully (2 bytes)
--- Sending Active Source command ---
HDMI CEC: Message (4 bytes): [40 82 10 00]
HDMI CEC: Message sent successfully (4 bytes)
```

## CEC Commands Reference

### Supported CEC Opcodes

| Command | Opcode | Description | Program |
|---------|--------|-------------|---------|
| Get CEC Version | 0x9F | Query CEC version | mxc_cec_test |
| Standby | 0x36 | Put TV in standby | mxc_cec_test |
| Image View On | 0x04 | Wake TV from standby | mxc_cec_wake |
| Text View On | 0x0D | Alternative wake command | mxc_cec_wake |
| Active Source | 0x82 | Declare as active source | mxc_cec_wake |
| Give Power Status | 0x8F | Query power status | mxc_cec_wake |
| Polling | 0x00 | Device presence check | Both |

### CEC Addressing

- **Source Address**: 0x4 (Playback Device)
- **TV Address**: 0x0 (TV/Display)
- **Message Format**: `[Source<<4 | Destination][Opcode][Parameters...]`

## Troubleshooting

### Common Issues

#### 1. Permission Denied
```
HDMI CEC: Failed to open /dev/mxc_hdmi_cec: Permission denied
```
**Solution:** Run with root privileges or fix permissions:
```bash
sudo chmod 666 /dev/mxc_hdmi_cec
```

#### 2. Device Not Found
```
ls: cannot access '/dev/mxc_hdmi_cec': No such file or directory
```
**Solutions:**
- Check if HDMI CEC driver is loaded: `dmesg | grep -i cec`
- Verify i.MX6 platform support
- Check kernel configuration for MXC HDMI CEC support

#### 3. Messages Send But TV Doesn't Respond
**Possible Causes:**
- TV CEC feature disabled (check TV settings menu)
- HDMI cable doesn't support CEC
- TV uses proprietary CEC implementation
- HDMI port doesn't support CEC

**TV Settings to Check:**
- HDMI-CEC / Anynet+ (Samsung)
- BRAVIA Sync (Sony)
- SimpLink (LG)
- HDMI Control / CEC Control

#### 4. Compilation Errors
```
fatal error: hdmi-cec.h: No such file or directory
```
**Solution:** Ensure you're in the correct directory with all source files.

#### 5. "Error reading response"
This is normal - the MXC CEC implementation may not support response reading via the same file descriptor.

### Debug Information

#### Check CEC Driver Status
```bash
# Check if CEC driver is loaded
dmesg | grep -i cec

# Check device node
ls -la /dev/mxc_hdmi_cec

# Check device major/minor numbers
cat /proc/devices | grep cec
```

#### Monitor CEC Traffic
```bash
# Use strace to monitor system calls
strace -e write,read,ioctl ./mxc_cec_test 2>&1 | grep mxc_hdmi_cec
```

## Technical Details

### MXC CEC Driver Interface

The programs use the Freescale/NXP MXC HDMI CEC driver interface:

#### IOCTLs Used:
- `HDMICEC_IOC_SETLOGICALADDR` - Set logical address
- `HDMICEC_IOC_STARTDEVICE` - Start CEC device
- `HDMICEC_IOC_STOPDEVICE` - Stop CEC device

#### Message Format:
Raw CEC messages are written directly to `/dev/mxc_hdmi_cec` using the standard CEC frame format.

### Physical Address
The programs use physical address `1.0.0.0` (0x1000) for the Active Source command. This may need adjustment based on your HDMI connection topology.

## Contributing

When modifying the CEC programs:

1. Test on actual hardware with CEC-capable TV
2. Verify message formats comply with CEC specification
3. Add proper error handling for new features
4. Update this BUILD.md file with new instructions

## References

- [HDMI CEC Specification](https://www.hdmi.org/)
- [i.MX6 Reference Manual](https://www.nxp.com/docs/en/reference-manual/IMX6DQRM.pdf)
- [Linux CEC Framework](https://www.kernel.org/doc/html/latest/userspace-api/media/cec/cec-intro.html)