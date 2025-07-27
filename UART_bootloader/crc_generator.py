import argparse

start_application_flash = 0x08004400
end_application_flash   = 0x0800FFFF

def crc16_ccitt(data: bytes, poly: int = 0x1021, init_crc: int = 0xFFFF, final_xor: int = 0x0000) -> int:
    crc = init_crc
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = (crc << 1) ^ poly
            else:
                crc <<= 1
            crc &= 0xFFFF
    return crc ^ final_xor

def main():
    parser = argparse.ArgumentParser(description="Calculate CRC-16 over a padded memory range.")
    parser.add_argument("filename", help="Path to the binary file")
    args = parser.parse_args()

    try:
        with open(args.filename, "rb") as f:
            original_data = f.read()

        # Calculate expected firmware region size in bytes
        firmware_total_size = end_application_flash - start_application_flash + 1

        # Pad the binary with 0xFF if it's smaller than the expected region
        padded_data = original_data.ljust(firmware_total_size, b'\xFF')

        # Calculate CRC over the full flash region (just like bootloader does)
        checksum = crc16_ccitt(padded_data)

        # Prepend the CRC in little endian
        crc_bytes = checksum.to_bytes(2, byteorder='little')
        final_data = crc_bytes + original_data

        # Save to output file
        base_name = args.filename.rsplit('.', 1)[0]
        output_filename = f"{base_name}_0x{checksum:04X}.khan"

        with open(output_filename, "wb") as f:
            f.write(final_data)

        print(f"✅ CRC (bootloader style) = 0x{checksum:04X}")
        print(f"📦 Output file saved: {output_filename}")

    except Exception as e:
        print(f"❌ Error: {e}")

if __name__ == "__main__":
    main()
