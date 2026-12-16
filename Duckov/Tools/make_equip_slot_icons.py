# -*- coding: utf-8 -*-
"""
인벤토리 빈 장비칸 아이콘 생성기 (원작 스프라이트 사용)
  입력: Extract/UI/Sprites/<스프라이트>/<스프라이트>.png
        원작 캐릭터 SlotCollection 의 slotIcon 이 가리키는 스프라이트 (resources.assets 에서 확인)
  출력: Resource/Inventory/IconArray/equip_slot_icons.dds
  포맷: 128x128 R8G8B8A8_UNORM Texture2DArray (hud_icons.dds 와 같은 형식), 밉맵 전체, 직선(straight) 알파
  슬라이스 순서 = EQUIP_SLOT enum 순서
      0 GUN_1, 1 GUN_2, 2 MELEE, 3 HEAD, 4 BODY, 5 FACE, 6 HEADSET, 7 BACKPACK, 8 TOTEM_1, 9 TOTEM_2
  원작 SlotDisplay/SlotIcon 은 60x60 칸에 preserveAspect 로 맞추므로, 여기서도 긴 변을 128 에 꽉 채우고 가운데 정렬한다.
  색은 전부 흰색(RGB=255)이고 모양은 알파에만 들어있다 -> 원작 색 #FFFFFF33 은 셰이더 vColor 로 준다
실행: python Tools/make_equip_slot_icons.py  (Duckov 폴더에서)
"""
import os
import struct
from PIL import Image

SIZE = 128

# 원작 SlotCollection 의 key -> slotIcon 스프라이트
SLOTS = [
    ("GUN_1",    "PictoIcon_Gun"),       # PrimaryWeapon
    ("GUN_2",    "PictoIcon_Gun"),       # SecondaryWeapon
    ("MELEE",    "swords"),              # MeleeWeapon
    ("HEAD",     "PictoIcon_Helmet"),    # Helmat
    ("BODY",     "Cloth"),               # Armor
    ("FACE",     "Glass"),               # FaceMask
    ("HEADSET",  "headphones"),          # Headset
    ("BACKPACK", "PictoIcon_Backpack"),  # Backpack
    ("TOTEM_1",  "PictoIcon_Gem"),       # Totem1
    ("TOTEM_2",  "PictoIcon_Gem"),       # Totem2
]


def load_alpha(root, name):
    """스프라이트 알파를 읽어 긴 변을 SIZE 에 맞추고(preserveAspect) 가운데에 놓는다"""
    src = Image.open(os.path.join(root, "Extract", "UI", "Sprites", name, name + ".png")).convert("RGBA")
    alpha = src.getchannel("A")
    scale = SIZE / max(alpha.size)
    w, h = max(1, round(alpha.size[0] * scale)), max(1, round(alpha.size[1] * scale))
    alpha = alpha.resize((w, h), Image.LANCZOS)
    out = Image.new("L", (SIZE, SIZE), 0)
    out.paste(alpha, ((SIZE - w) // 2, (SIZE - h) // 2))
    return out


# ---------------------------------------------------------------- DDS 저장

def build_mips(mask128):
    """알파만 줄여가며 밉 체인을 만든다 (RGB 는 항상 흰색이라 가장자리 색 번짐 없음)"""
    mips, cur = [], mask128
    while True:
        rgba = Image.merge("RGBA", (Image.new("L", cur.size, 255),) * 3 + (cur,))
        mips.append(rgba.tobytes())
        if cur.size[0] == 1:
            break
        cur = cur.resize((cur.size[0] // 2, cur.size[1] // 2), Image.BOX)
    return mips


def write_dds(path, slices):
    mip_count = len(slices[0])
    DDSD = 0x1 | 0x2 | 0x4 | 0x8 | 0x1000 | 0x20000           # CAPS|HEIGHT|WIDTH|PITCH|PIXELFORMAT|MIPMAPCOUNT
    CAPS = 0x1000 | 0x8 | 0x400000                             # TEXTURE|COMPLEX|MIPMAP
    header = struct.pack("<4s7I", b"DDS ", 124, DDSD, SIZE, SIZE, SIZE * 4, 0, mip_count)
    header += b"\0" * 44                                       # reserved1[11]
    header += struct.pack("<2I4s5I", 32, 0x4, b"DX10", 0, 0, 0, 0, 0)  # DDS_PIXELFORMAT (FOURCC)
    header += struct.pack("<5I", CAPS, 0, 0, 0, 0)
    # DX10 확장: DXGI_FORMAT_R8G8B8A8_UNORM(28), TEXTURE2D(3), misc 0, arraySize, 직선 알파(1)
    header += struct.pack("<5I", 28, 3, 0, len(slices), 1)
    with open(path, "wb") as f:
        f.write(header)
        for mips in slices:                                    # 슬라이스마다 밉 0 ~ 끝 순서
            for data in mips:
                f.write(data)


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = os.path.join(root, "Resource", "Inventory", "IconArray", "equip_slot_icons.dds")

    masks = [load_alpha(root, sprite) for _, sprite in SLOTS]
    write_dds(out, [build_mips(mk) for mk in masks])
    print("저장:", out)

    # 확인용 미리보기 (원작처럼 흰색 알파 0.2 로 어두운 칸 위에 그린 모습 + 원래 밝기)
    prev_dir = os.environ.get("ICON_PREVIEW_DIR")
    if prev_dir:
        sheet = Image.new("RGBA", (SIZE * 5 + 60, (SIZE + 16) * 4), (30, 50, 70, 255))
        for row, a in ((0, 1.0), (2, 0.2)):
            for i, mk in enumerate(masks):
                x, y = 10 + (i % 5) * (SIZE + 10), 10 + (row + i // 5) * (SIZE + 16)
                icon = Image.merge("RGBA", (Image.new("L", mk.size, 255),) * 3 + (mk.point(lambda v: int(v * a)),))
                sheet.alpha_composite(icon, (x, y))
        sheet.save(os.path.join(prev_dir, "equip_slot_icons_preview.png"))


if __name__ == "__main__":
    main()
