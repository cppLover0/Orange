iso_dir = build/iso
ARCH     ?= $(shell uname -m)
TARGET   ?= orange-$(ARCH).iso
efi_image ?= loaders/efistub/build/bootx64.efi

ovmf_dir = build/ovmf
ovmf_fd  = $(ovmf_dir)/OVMF.fd
ovmf_url = https://retrage.github.io/edk2-nightly/bin/RELEASEX64_OVMF.fd
qemu_flags = -m 1G -M q35 -no-reboot -serial stdio -d int -no-shutdown -enable-kvm -cpu host

qemu = qemu-system-$(ARCH)

iso_efistub_base: $(efi_image)
	rm -rf $(iso_dir) $(TARGET)
	@mkdir -p $(iso_dir)/EFI/BOOT
	cp -rf "orange/rootfs"/* $(iso_dir)
	cp $(efi_image) $(iso_dir)/EFI/BOOT/BOOTX64.EFI
	dd if=/dev/zero of=$(iso_dir)/efiboot.img bs=1M count=4
	mformat -i $(iso_dir)/efiboot.img
	mmd -i $(iso_dir)/efiboot.img ::/EFI
	mmd -i $(iso_dir)/efiboot.img ::/EFI/BOOT
	mcopy -i $(iso_dir)/efiboot.img $(efi_image) ::/EFI/BOOT/BOOTX64.EFI
	cp -rf boot.orange-config $(iso_dir)/boot

iso_efistub: iso_efistub_base
	xorriso -as mkisofs -R -J -eltorito-alt-boot -e efiboot.img -no-emul-boot -isohybrid-gpt-basdat -o $(TARGET) $(iso_dir)

iso_efistub_gpt: iso_efistub_base
	xorriso -as mkisofs -R -J -e efiboot.img -no-emul-boot -append_partition 2 0xef $(iso_dir)/efiboot.img -appended_part_as_gpt -o $(TARGET) $(iso_dir)

$(efi_image):
	make -C loaders/efistub

$(ovmf_fd):
	@mkdir -p $(ovmf_dir)
	curl -fL --retry 3 -o $@ "$(ovmf_url)"

ovmf: $(ovmf_fd)

run: iso_efistub ovmf
	$(qemu) -bios $(ovmf_fd) -cdrom $(TARGET) $(qemu_flags)

clean_efistub:
	rm -rf $(efi_image)

run_recompile_efistub: clean_efistub iso_efistub ovmf
	$(qemu) -bios $(ovmf_fd) -cdrom $(TARGET) $(qemu_flags)

run_recompile_efistub_gpt: clean_efistub iso_efistub_gpt ovmf
	$(qemu) -bios $(ovmf_fd) -cdrom $(TARGET) $(qemu_flags)

clean:
	rm -rf build