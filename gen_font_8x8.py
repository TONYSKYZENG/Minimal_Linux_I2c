from PIL import Image, ImageFont, ImageDraw

def generate_8x8_font_fixed():
    font = ImageFont.load_default()
    
    with open("font8x8.h", "w") as f:
        f.write("const unsigned char font8x8[][8] = {\n")
        
        for i in range(32, 127):
            char = chr(i)
            # 先做一个大一点的画布来捕捉字符
            temp_img = Image.new('1', (16, 16), 0)
            temp_draw = ImageDraw.Draw(temp_img)
            temp_draw.text((0, 0), char, font=font, fill=1)
            
            # 找到字符的实际像素边界 (left, top, right, bottom)
            bbox = temp_img.getbbox()
            
            # 创建最终的 8x8 画布
            img = Image.new('1', (8, 8), 0)
            if bbox:
                w = bbox[2] - bbox[0]
                h = bbox[3] - bbox[1]
                # 计算居中偏移
                off_x = (8 - w) // 2
                off_y = (8 - h) // 2
                # 将截取到的字符粘贴到 8x8 中心
                char_crop = temp_img.crop(bbox)
                img.paste(char_crop, (off_x, off_y))

            # 纵向取模导出
            f.write("    { ")
            cols = []
            for x in range(8):
                col_byte = 0
                for y in range(8):
                    if img.getpixel((x, y)):
                        col_byte |= (1 << y)
                cols.append(f"0x{col_byte:02X}")
            f.write(", ".join(cols))
            f.write(f" }}, // '{char}'\n")
            
        f.write("};\n")

generate_8x8_font_fixed()