# SPDX-License-Identifier: GPL-3.0-only
# Extract from the unmodified SDK before compiling the app.
import sys
sys.path.insert(0,'/fruit/sdk/layout')
from phonekit.picture import key
from phonekit.game import joaat
from pathlib import Path
sdk=Path('/fruit/sdk/runtime/fbstation.c').read_text()
with open('probe149/build/photo_key.h','w') as f:
    # Use the SDK's own picture.key equivalent (public-domain MurmurHash3).
    begin=sdk.index('static uint64_t mm_rotl(')
    end=sdk.index('uint64_t fb_station_icon_key(',begin)
    print(sdk[begin:end],file=f)
# Synthetic test data only. This table is never linked into the app.
with open('probe149/build/names.h','w') as f:
    print('static const struct photo_name names[]={',file=f)
    for code in (0x12340001,0x12340002,0x12340003,0x12340004,0x12340005,0x12340006,0x92345ABC,1,99,1000,0x7FFFFFFF,0x80000000,0xFFFFFFFE,*range(10000000,10000100)):
        name='GALLERY_APP_%d'%(code if code<2**31 else code-2**32)
        print('{0x%Xu,0x%Xu,0x%Xu,0x%Xull,0x%Xull},'%(code,joaat(name.lower()),joaat(name),key(name.lower()),key(name)),file=f)
    print('};',file=f)

# Reuse only the two read-only Gallery dictionary helpers from the pinned SDK.
src=Path('/fruit/sdk/runtime/owntex.c').read_text()
with open('probe149/build/gallery_lookup.h','w') as f:
    for func in ('static int ot_store_key(', 'static uint64_t ot_member_key('):
        start=src.index(func)
        body=src[start:src.index('\n}',start)+2]
        assert 'ot_dw' not in body and 'ot_post' not in body
        print(body,file=f)
