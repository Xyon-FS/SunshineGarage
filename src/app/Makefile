APP_SRCS := ../probe148/capture.c
APP_CFLAGS := -I. -I../garage-scooter139
APP := garagename
DESKTOP_CC := cc -I../garage-scooter139 -DIDS_TEST -DAUTO_SEARCH_TEST
include ../local/FruitBasket/sdk/app.mk
build/desktop-test build/garagename.elf: build/verified.h build/items.inc $(wildcard ../garage-scooter139/*.h)

build/items.inc build/verified.h: build/%: ../garage-auto112/build/%
	mkdir -p build
	cp $< $@

.PHONY: test-errors
test-errors: build/desktop-test
	cd build && MG295_FAST=0 SUN_COLD_HIDE=3 ./desktop-test
	cd build && MG295_FAST=0 SUN_COLD_HIDE=4 ./desktop-test
	cd build && MG295_FAST=0 SUN_COLD_HIDE=4 SUN_COLD_CHANGED=1 ./desktop-test
	cd build && SUN_INDEX_HIDE=1 ./desktop-test
	cd build && MG295_FAST=0 SUN_INTERRUPT=1 ./desktop-test
	cd build && MG295_FAST=6 SUN_ISOLATE=1 ./desktop-test
	cd build && MG295_FAST=11 SUN_ISOLATE=1 ./desktop-test
	cd build && SUN_ARROWS=1 ./desktop-test
	cd build && MG295_FAST=0 MG_ONLY_DEPOT=1 ./desktop-test
	cd build && MG295_FAST=0 MG_ONLY_GARAGE=1 ./desktop-test
	cd build && MG295_FAST=0 MG_MULTI=1 MG_NO_ACTIVE=1 MG_IMPOUND=1 MG311_TWO=1 MG_SPLIT=1 ./desktop-test
	cd build && MG295_FAST=0 MG_MULTI=1 MG_IMPOUND=1 MG311_TWO=1 MG_SPLIT=1 ./desktop-test
	cd build && MG295_FAST=0 MG_UNKNOWN_ROOT=1 ./desktop-test
	cd build && MG295_FAST=0 MG309_MORE=1 MG311_TWO=1 MG_SPLIT=1 ./desktop-test
	cd build && MG295_FAST=0 MG_IMPOUND=1 MG311_TWO=1 MG_SPLIT=1 ./desktop-test
	cd build && MG295_FAST=0 MG_IMPOUND=1 MG_NO_ACTIVE=1 MG311_TWO=1 MG_SPLIT=1 ./desktop-test
	cd build && SUN_CAMERA_RETURN=1 ./desktop-test
	cd build && SUN_REOPEN=1 ./desktop-test
	cd build && MG201_ACTIVE=1 ./desktop-test
	cd build && for i in 51 52 53 54 55 56 57 58; do GARAGE_TEST=$$i ./desktop-test || exit 1; done
