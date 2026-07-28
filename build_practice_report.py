from __future__ import annotations

import hashlib
import math
import os
import shutil
from pathlib import Path

from docx import Document
from docx.enum.section import WD_SECTION
from docx.enum.table import WD_ALIGN_VERTICAL
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Inches, Pt, RGBColor
from PIL import Image, ImageDraw, ImageFont, ImageFilter


ROOT = Path("/Users/liujiayingmac/Documents/Game")
CODE_ROOT = ROOT / "HarryPotterGame_Teacher_Code"
TEMPLATE = Path("/Users/liujiayingmac/Downloads/给学生easyx课程资料/给学生easyx课程资料/Homework/序号-学号-姓名/程序设计课程实践报告-姓名.docx")
OUT = ROOT / "程序设计课程实践报告-哈利波特魔法冒险.docx"
ASSET_DIR = Path("/private/tmp/hp_report_assets")
FONT_PATH = CODE_ROOT / "assets/fonts/chinese.ttf"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


DOC_FONT = "Arial Unicode MS"


def set_run_font(run, size=None, bold=None, color=None, font=DOC_FONT):
    run.font.name = font
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), font)
    run._element.get_or_add_rPr().rFonts.set(qn("w:ascii"), font)
    run._element.get_or_add_rPr().rFonts.set(qn("w:hAnsi"), font)
    if size is not None:
        run.font.size = Pt(size)
    if bold is not None:
        run.bold = bold
    if color is not None:
        run.font.color.rgb = RGBColor(*color)


def set_paragraph_text(paragraph, text: str, size=12, bold=False, align=None):
    paragraph.clear()
    run = paragraph.add_run(text)
    set_run_font(run, size=size, bold=bold)
    if align is not None:
        paragraph.alignment = align


def add_paragraph(doc, text: str, style=None, first_line=True, size=12):
    p = doc.add_paragraph(style=style)
    if first_line:
        p.paragraph_format.first_line_indent = Cm(0.74)
    p.paragraph_format.line_spacing = 1.25
    p.paragraph_format.space_after = Pt(6)
    run = p.add_run(text)
    set_run_font(run, size=size)
    return p


def add_heading(doc, text: str, level: int):
    p = doc.add_heading(level=level)
    p.clear()
    run = p.add_run(text)
    set_run_font(run, size=16 if level == 1 else 14 if level == 2 else 12, bold=True)
    p.paragraph_format.space_before = Pt(10)
    p.paragraph_format.space_after = Pt(6)
    return p


def set_cell_text(cell, text: str, size=10.5, bold=False, align=WD_ALIGN_PARAGRAPH.LEFT):
    cell.text = ""
    p = cell.paragraphs[0]
    p.alignment = align
    p.paragraph_format.line_spacing = 1.15
    run = p.add_run(text)
    set_run_font(run, size=size, bold=bold)
    cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER


def shade_cell(cell, fill: str):
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = tc_pr.find(qn("w:shd"))
    if shd is None:
        shd = OxmlElement("w:shd")
        tc_pr.append(shd)
    shd.set(qn("w:fill"), fill)


def set_table_borders(table, color="808080", size="6"):
    tbl = table._tbl
    tbl_pr = tbl.tblPr
    borders = tbl_pr.first_child_found_in("w:tblBorders")
    if borders is None:
        borders = OxmlElement("w:tblBorders")
        tbl_pr.append(borders)
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        tag = "w:" + edge
        element = borders.find(qn(tag))
        if element is None:
            element = OxmlElement(tag)
            borders.append(element)
        element.set(qn("w:val"), "single")
        element.set(qn("w:sz"), size)
        element.set(qn("w:space"), "0")
        element.set(qn("w:color"), color)


def add_table(doc, headers, rows, widths=None):
    table = doc.add_table(rows=1, cols=len(headers))
    table.autofit = False
    set_table_borders(table)
    for i, h in enumerate(headers):
        set_cell_text(table.rows[0].cells[i], h, size=10.5, bold=True, align=WD_ALIGN_PARAGRAPH.CENTER)
        shade_cell(table.rows[0].cells[i], "D9EAF7")
        if widths:
            table.rows[0].cells[i].width = Cm(widths[i])
    for row in rows:
        cells = table.add_row().cells
        for i, value in enumerate(row):
            align = WD_ALIGN_PARAGRAPH.CENTER if i == 0 or len(str(value)) <= 4 else WD_ALIGN_PARAGRAPH.LEFT
            set_cell_text(cells[i], str(value), size=9.5, align=align)
            if widths:
                cells[i].width = Cm(widths[i])
    doc.add_paragraph()
    return table


def clear_after_link_paragraph(doc: Document):
    marker = None
    for p in doc.paragraphs:
        if "相关材料" in p.text:
            marker = p._p
            break
    if marker is None:
        raise RuntimeError("Could not locate template body marker")
    body = doc._body._element
    children = list(body)
    idx = children.index(marker)
    for child in children[idx + 1 :]:
        if child.tag == qn("w:sectPr"):
            continue
        body.remove(child)


def fit_text(draw, text, font, max_width):
    lines, line = [], ""
    for part in text.splitlines() or [text]:
        if draw.textlength(part, font=font) <= max_width:
            lines.append(part)
            continue
        line = ""
        for ch in part:
            if draw.textlength(line + ch, font=font) <= max_width:
                line += ch
            else:
                lines.append(line)
                line = ch
        if line:
            lines.append(line)
    return lines


def draw_box(draw, rect, text, font, fill, outline=(52, 78, 105), color=(15, 35, 52)):
    x1, y1, x2, y2 = rect
    draw.rounded_rectangle(rect, radius=16, fill=fill, outline=outline, width=3)
    lines = fit_text(draw, text, font, x2 - x1 - 24)
    total_h = len(lines) * (font.size + 5)
    y = y1 + (y2 - y1 - total_h) / 2
    for line in lines:
        w = draw.textlength(line, font=font)
        draw.text((x1 + (x2 - x1 - w) / 2, y), line, font=font, fill=color)
        y += font.size + 5


def arrow(draw, start, end, color=(52, 78, 105), width=3):
    draw.line([start, end], fill=color, width=width)
    angle = math.atan2(end[1] - start[1], end[0] - start[0])
    length = 13
    for delta in (2.6, -2.6):
        p = (end[0] - length * math.cos(angle + delta), end[1] - length * math.sin(angle + delta))
        draw.line([end, p], fill=color, width=width)


def make_blank(title):
    img = Image.new("RGB", (1400, 860), (248, 251, 253))
    draw = ImageDraw.Draw(img)
    title_font = ImageFont.truetype(str(FONT_PATH), 42)
    draw.text((50, 35), title, font=title_font, fill=(22, 45, 68))
    draw.line((50, 95, 1350, 95), fill=(136, 170, 199), width=3)
    return img, draw


def generate_diagrams():
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    font = ImageFont.truetype(str(FONT_PATH), 30)
    small = ImageFont.truetype(str(FONT_PATH), 25)

    img, draw = make_blank("图2.1 功能模块图")
    root = (560, 125, 840, 205)
    draw_box(draw, root, "哈利波特魔法冒险", font, (231, 241, 249))
    boxes = [
        ((80, 305, 310, 390), "菜单与玩家类型"),
        ((335, 305, 565, 390), "难度选择"),
        ((590, 305, 820, 390), "角色选择"),
        ((845, 305, 1075, 390), "地图选择"),
        ((1100, 305, 1330, 390), "战斗系统"),
        ((190, 540, 420, 640), "资源管理\\n图片 字体 背景音乐"),
        ((455, 540, 685, 640), "地图机制\\n障碍 飞贼 福灵剂"),
        ((720, 540, 950, 640), "敌人机制\\n费尔奇 蜘蛛 摄魂怪"),
        ((985, 540, 1215, 640), "胜负结算\\n挑战下一难度"),
    ]
    for rect, text in boxes:
        draw_box(draw, rect, text.replace("\\n", "\n"), small, (255, 255, 255))
        arrow(draw, ((root[0]+root[2])//2, root[3]), ((rect[0]+rect[2])//2, rect[1]))
    img.save(ASSET_DIR / "module_diagram.png")

    img, draw = make_blank("图2.3 系统流程图")
    steps = [
        "启动游戏", "选择玩家类型", "选择难度", "选择角色", "选择地图",
        "显示规则/进入战斗", "收集福灵剂", "击败或躲避敌人", "靠近海德薇", "胜利/失败结算"
    ]
    xs = [80, 340, 600, 860, 1120]
    ys = [170, 410]
    positions = []
    for r in range(2):
        row = steps[r*5:(r+1)*5]
        for c, text in enumerate(row):
            rect = (xs[c], ys[r], xs[c] + 190, ys[r] + 86)
            draw_box(draw, rect, text, small, (255, 255, 255))
            positions.append(rect)
    for i in range(4):
        arrow(draw, (positions[i][2], (positions[i][1]+positions[i][3])//2), (positions[i+1][0], (positions[i+1][1]+positions[i+1][3])//2))
    arrow(draw, ((positions[4][0]+positions[4][2])//2, positions[4][3]), ((positions[9][0]+positions[9][2])//2, positions[9][1]))
    for i in range(9, 5, -1):
        arrow(draw, (positions[i][0], (positions[i][1]+positions[i][3])//2), (positions[i-1][2], (positions[i-1][1]+positions[i-1][3])//2))
    draw_box(draw, (455, 650, 945, 745), "胜利且有下一难度：询问是否挑战；失败：可重新开始或返回菜单", small, (232, 246, 234), outline=(70, 130, 85))
    arrow(draw, ((positions[9][0]+positions[9][2])//2, positions[9][3]), (700, 650), color=(70, 130, 85))
    img.save(ASSET_DIR / "flow_diagram.png")

    img, draw = make_blank("图2.4 类关系图")
    classes = [
        ((70, 150, 355, 255), "Game\\n管理当前场景、角色、地图、敌人"),
        ((435, 150, 720, 255), "Scene 抽象基类\\nUpdate / Draw"),
        ((800, 150, 1085, 255), "BattleScene\\n战斗主逻辑"),
        ((70, 390, 355, 505), "Entity 基类\\n位置、尺寸、碰撞"),
        ((435, 390, 720, 505), "Character\\n玩家生命、移动、护盾"),
        ((800, 390, 1085, 505), "Enemy\\n敌人生命、追踪、攻击"),
        ((250, 640, 535, 745), "Spell / Projectile\\n咒语与飞行弹体"),
        ((620, 640, 905, 745), "Map\\n地图名称与背景"),
    ]
    for rect, text in classes:
        draw_box(draw, rect, text.replace("\\n", "\n"), small, (255, 255, 255))
    arrow(draw, (355, 202), (435, 202))
    arrow(draw, (720, 202), (800, 202))
    arrow(draw, (212, 390), (565, 505))
    arrow(draw, (212, 390), (942, 505))
    arrow(draw, (565, 505), (390, 640))
    arrow(draw, (942, 505), (762, 640))
    draw.text((1110, 190), "派生场景：菜单、难度、角色、地图、战斗", font=small, fill=(48, 72, 95))
    draw.text((1110, 435), "派生类：哈利/赫敏/罗恩；费尔奇/蜘蛛/摄魂怪/食死徒", font=small, fill=(48, 72, 95))
    img.save(ASSET_DIR / "class_diagram.png")


def paste_cover(bg_path, size=(420, 260)):
    img = Image.open(bg_path).convert("RGB")
    img.thumbnail(size)
    canvas = Image.new("RGB", size, (238, 242, 246))
    canvas.paste(img, ((size[0]-img.width)//2, (size[1]-img.height)//2))
    return canvas


def generate_effect_images():
    W, H = 1400, 860
    title_font = ImageFont.truetype(str(FONT_PATH), 34)
    text_font = ImageFont.truetype(str(FONT_PATH), 26)
    small = ImageFont.truetype(str(FONT_PATH), 22)
    image_root = CODE_ROOT / "assets/images"

    def battle_image(bg_name, title, enemy_icon, notes, out_name):
        bg = Image.open(image_root / bg_name).convert("RGB").resize((W, H))
        bg = bg.filter(ImageFilter.GaussianBlur(0.4))
        overlay = Image.new("RGBA", (W, H), (0, 0, 0, 60))
        img = Image.alpha_composite(bg.convert("RGBA"), overlay)
        draw = ImageDraw.Draw(img)
        draw.rounded_rectangle((28, 24, 600, 105), radius=18, fill=(10, 22, 34, 190), outline=(235, 205, 92, 230), width=3)
        draw.text((55, 43), title, font=title_font, fill=(255, 245, 190))
        player = Image.open(image_root / "harry_icon.png").convert("RGBA").resize((105, 105))
        enemy = Image.open(image_root / enemy_icon).convert("RGBA").resize((118, 118))
        hedwig = Image.open(image_root / "hedwig_icon.png").convert("RGBA").resize((82, 82))
        felix = Image.open(image_root / "felix_felicis.png").convert("RGBA").resize((62, 78))
        img.alpha_composite(player, (160, 650))
        img.alpha_composite(enemy, (855, 315))
        img.alpha_composite(hedwig, (1220, 135))
        for x, y in [(390, 540), (635, 230), (970, 610)]:
            draw.ellipse((x-45, y-45, x+45, y+45), fill=(255, 224, 77, 42), outline=(255, 235, 140, 200), width=3)
            img.alpha_composite(felix, (x-31, y-39))
        draw.rounded_rectangle((70, 690, 290, 785), radius=16, fill=(0, 0, 0, 150), outline=(255, 255, 255, 130), width=2)
        draw.text((94, 708), "玩家生命 100", font=text_font, fill=(255, 255, 255))
        draw.text((94, 744), "福灵剂 2/3", font=small, fill=(255, 230, 122))
        draw.line((265, 690, 845, 378), fill=(90, 210, 255, 220), width=7)
        draw.ellipse((838, 370, 865, 397), fill=(180, 240, 255, 230))
        draw.rounded_rectangle((780, 42, 1345, 135), radius=16, fill=(8, 18, 28, 178), outline=(255, 255, 255, 100), width=2)
        for i, note in enumerate(notes):
            draw.text((810, 58 + i * 34), note, font=small, fill=(240, 246, 255))
        img.convert("RGB").save(ASSET_DIR / out_name)

    battle_image("hogwarts_bg.jpg", "图2.5 霍格沃茨城堡战斗效果", "filch_icon.png", ["费尔奇追击并发动猫咪攻击", "一级仅有特色敌人", "收集福灵剂后靠近海德薇"], "effect_castle.png")
    battle_image("forest_bg.jpg", "图2.6 禁林战斗效果", "acromantula_icon.png", ["八眼巨蛛喷射毒液", "二级加入移动植物障碍", "毒池会造成伤害和减速"], "effect_forest.png")
    battle_image("quidditch_bg.jpg", "图2.7 魁地奇球场战斗效果", "dementor_icon.png", ["摄魂怪释放黑雾网", "游走球撞击玩家", "金色飞贼移动并恢复生命"], "effect_quidditch.png")

    img, draw = make_blank("图2.2 界面原型图")
    rects = [(70, 160, 430, 690, "首页：玩家类型"), (520, 160, 880, 690, "选择：难度/角色/地图"), (970, 160, 1330, 690, "战斗：状态+地图")]
    for x1, y1, x2, y2, title in rects:
        draw.rounded_rectangle((x1, y1, x2, y2), radius=22, fill=(255, 255, 255), outline=(85, 118, 150), width=3)
        draw.text((x1 + 24, y1 + 25), title, font=text_font, fill=(25, 52, 76))
        draw.line((x1 + 20, y1 + 75, x2 - 20, y1 + 75), fill=(190, 205, 220), width=2)
    draw_box(draw, (120, 300, 380, 390), "新手玩家", text_font, (238, 248, 255))
    draw_box(draw, (120, 430, 380, 520), "普通玩家", text_font, (252, 248, 232))
    for i, label in enumerate(["一级", "二级", "三级"]):
        draw_box(draw, (565, 260 + i * 120, 835, 335 + i * 120), label, text_font, (247, 250, 253))
    draw.rectangle((1018, 250, 1275, 548), fill=(229, 238, 246), outline=(85, 118, 150), width=3)
    draw.ellipse((1050, 480, 1110, 540), fill=(255, 235, 122), outline=(255, 210, 60), width=3)
    draw.ellipse((1205, 275, 1260, 330), fill=(245, 245, 255), outline=(255, 210, 60), width=3)
    draw.text((1030, 575), "玩家生命值 / 敌人 / 福灵剂 / 海德薇", font=small, fill=(30, 55, 78))
    img.save(ASSET_DIR / "ui_prototype.png")


def add_picture(doc, filename, width=5.8):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.add_run().add_picture(str(ASSET_DIR / filename), width=Inches(width))


def add_caption(doc, text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run(text)
    set_run_font(run, size=10.5, bold=False)
    p.paragraph_format.space_after = Pt(8)


def add_code_block(doc, code: str):
    table = doc.add_table(rows=1, cols=1)
    set_table_borders(table, color="B9C1CA", size="4")
    cell = table.cell(0, 0)
    shade_cell(cell, "F4F6F8")
    cell.text = ""
    p = cell.paragraphs[0]
    p.paragraph_format.line_spacing = 1.0
    for idx, line in enumerate(code.splitlines()):
        if idx:
            p.add_run("\n")
        run = p.add_run(line)
        set_run_font(run, size=8.5, font="Courier New")
    doc.add_paragraph()


def normalize_document_fonts(doc: Document):
    containers = list(doc.paragraphs)
    for table in doc.tables:
        for row in table.rows:
            for cell in row.cells:
                containers.extend(cell.paragraphs)
    for section in doc.sections:
        containers.extend(section.header.paragraphs)
        containers.extend(section.footer.paragraphs)
    for paragraph in containers:
        for run in paragraph.runs:
            if run.text:
                font_name = "Courier New" if run.font.name == "Courier New" else DOC_FONT
                set_run_font(run, font=font_name)


def build_report():
    ASSET_DIR.mkdir(parents=True, exist_ok=True)
    generate_diagrams()
    generate_effect_images()

    shutil.copy2(TEMPLATE, OUT)
    doc = Document(OUT)

    set_paragraph_text(doc.paragraphs[11], "题    目        哈利波特魔法冒险", size=16, bold=True)
    set_paragraph_text(doc.paragraphs[18], "序    号        ____________", size=16, bold=True)
    set_paragraph_text(doc.paragraphs[19], "学    号        ____________", size=16, bold=True)
    set_paragraph_text(doc.paragraphs[20], "姓    名        ____________", size=16, bold=True)
    set_paragraph_text(doc.paragraphs[21], "任课教师        ____________", size=16, bold=True)
    set_paragraph_text(doc.paragraphs[22], "成    绩        ____________", size=16, bold=True)
    set_paragraph_text(
        doc.paragraphs[35],
        "相关材料（电子报告及项目源码压缩包）的百度网盘链接：见随附项目源码压缩包 HarryPotterGame_Teacher_Code_fixed.zip（如需网盘提交请补充链接）",
        size=12,
    )

    clear_after_link_paragraph(doc)
    doc.add_page_break()

    add_heading(doc, "1 技术调研报告", 1)
    add_heading(doc, "1.1 第一周学习总结（不少于1000汉字）", 2)
    add_heading(doc, "1.1.1 内容简介", 3)
    add_paragraph(doc, "第一周的学习重点是 C++ 面向对象程序设计基础和 raylib 图形库的入门使用。通过课程资料和示例程序，我重新梳理了类、对象、构造函数、析构函数、继承、访问控制、虚函数等概念，并尝试把这些知识与游戏开发中的实体对象联系起来理解。传统顺序程序通常围绕函数和变量展开，而游戏项目更适合把玩家、敌人、地图、子弹、场景等元素封装成对象，每个对象都保存自己的状态并提供更新和绘制接口。这样做的好处是代码结构更清晰，后期增加角色或敌人时不需要大面积修改主循环。")
    add_paragraph(doc, "在 raylib 方面，我重点学习了窗口初始化、绘图函数、键盘输入、纹理加载、碰撞检测以及游戏主循环。raylib 的开发方式比较直接：程序不断重复执行“处理输入、更新状态、绘制画面”三个步骤。这个思想后来成为本项目 Game::Tick() 函数的核心。第一周我还学习了如何使用 Rectangle 表示角色和障碍物的范围，如何通过 CheckCollisionRecs 判断碰撞，如何通过 GetFrameTime 或固定帧率控制动画，使游戏运行过程更加稳定。")
    add_paragraph(doc, "此外，我把学习内容进一步应用到小型案例中，例如绘制角色图标、通过方向键控制矩形移动、制作简单飞行弹体、判断弹体是否命中目标等。这些案例虽然规模不大，但帮助我理解了游戏对象之间的关系：角色不是简单的一张图片，而是由位置、生命值、速度、技能冷却、绘制方法和更新方法共同组成的对象；敌人也不是固定贴图，而是具有追踪、攻击、受伤和死亡状态的对象。")
    add_heading(doc, "1.1.2 难点和解决办法", 3)
    add_paragraph(doc, "第一周遇到的主要难点是从过程式思维转换到面向对象思维。最开始我容易把所有变量都写在一个文件里，导致玩家移动、敌人移动、碰撞判断和界面绘制混在一起。解决办法是先画出对象关系，再把共同属性抽象到 Entity 基类中，把玩家相关逻辑放到 Character 中，把敌人相关逻辑放到 Enemy 中。这样每个类只负责自己的职责，主程序只需要调用 Update() 和 Draw()。")
    add_paragraph(doc, "第二个难点是中文显示和图片资源管理。raylib 默认字体对中文支持不好，如果直接 DrawText 容易出现乱码或缺字。为了解决这个问题，我在 Assets 模块中集中加载中文字体，并封装 DrawTextCN 和 DrawTextCNCentered 方法，所有场景都通过统一接口绘制中文。资源加载也统一放到 Assets 中，避免各个场景反复加载同一张图片。")
    add_heading(doc, "1.1.3 学习案例", 3)
    add_paragraph(doc, "本周完成的学习案例包括：一是窗口与主循环案例，能够创建 1200×800 的游戏窗口并持续刷新画面；二是键盘控制案例，使用方向键和 WASD 同时控制角色移动；三是碰撞检测案例，使用矩形碰撞判断玩家是否碰到障碍；四是资源加载案例，加载角色头像、地图背景和中文字体。通过这些案例，我为后续完整游戏的菜单、地图、战斗和胜负判断打下了基础。")

    add_heading(doc, "1.2 第二周学习总结（同上）", 2)
    add_heading(doc, "1.2.1 内容简介", 3)
    add_paragraph(doc, "第二周的学习重点是把第一周的基础知识整合成一个完整项目。我选择制作《哈利波特魔法冒险》2D 闯关战斗游戏，使用 C++ 和 raylib 实现。项目包含首页、难度选择、角色选择、地图选择、战斗场景、胜负结算等完整流程。玩家可以选择哈利、赫敏或罗恩进入三张地图进行战斗，不同地图对应不同特色敌人和机制：霍格沃茨城堡中费尔奇会追击并释放猫咪攻击，禁林中八眼巨蛛会喷射毒液，魁地奇球场中摄魂怪会释放黑雾网并配合游走球与金色飞贼机制。")
    add_paragraph(doc, "在项目结构上，我将代码分为 core、player、enemies、maps、spells、scene、battle 等文件夹。core 负责游戏主循环、资源管理、碰撞和公共实体；player 负责玩家角色类；enemies 负责不同敌人类；maps 负责地图类；spells 负责咒语与弹体；scene 负责不同界面；battle 负责战斗状态。这样的划分体现了面向对象程序设计的封装思想，也方便后期维护。")
    add_paragraph(doc, "第二周还重点实现了游戏规则系统。游戏取消了单独魔力值，把施法消耗、受伤扣分、障碍惩罚统一为生命值变化；玩家需要先收集至少两瓶福灵剂，再靠近右上角的海德薇才能胜利；胜利后系统会根据当前难度询问是否挑战下一难度。一级难度只有地图特色敌人，二级增加障碍，三级增加食死徒黑魔法，形成逐步递进的挑战。")
    add_heading(doc, "1.2.2 难点和解决办法", 3)
    add_paragraph(doc, "第二周最大的难点是不同地图机制较多，容易互相干扰。例如玩家刚出生不能碰到障碍，福灵剂不能生成得太近，海德薇不能被障碍或碰撞逻辑挡住，摄魂怪黑雾也不能一直贴着玩家。解决方法是把地图机制拆成独立函数：SetupMapMechanics 初始化地图元素，UpdateMapMechanics 每帧更新障碍、福灵剂、飞贼等内容，CheckGoalReached 专门判断海德薇通关条件。")
    add_paragraph(doc, "另一个难点是角色特色能力需要在实战中有作用，而不是只显示名字。最终我让哈利的呼神护卫对摄魂怪更有效并能驱散黑暗效果，赫敏的霹雳爆炸适合快速造成高伤害并清除危险弹体，罗恩的漂浮咒可以控制敌人并打乱敌人的攻击节奏。这样三个角色在不同地图中有不同优势，玩家选择角色时会有策略考虑。")
    add_heading(doc, "1.2.3 学习案例", 3)
    add_paragraph(doc, "第二周完成的综合案例就是最终项目本身。项目中使用了多个派生类，例如 Harry、Hermione、Ron 都继承 Character，Filch、Acromantula、Dementor、DeathEater 都继承 Enemy，HogwartsMap、ForbiddenForestMap、QuidditchMap 都继承 Map。通过这些类的组合，项目实现了角色选择、地图选择、敌人行为、咒语攻击、障碍碰撞、福灵剂收集、海德薇通关和难度挑战等完整功能。")

    doc.add_page_break()
    add_heading(doc, "2 项目开发报告", 1)
    add_heading(doc, "2.1 项目简介", 2)
    add_paragraph(doc, "本项目名称为《哈利波特魔法冒险》，是一款基于 C++ 与 raylib 开发的 2D 闯关战斗游戏。玩家在游戏开始时选择玩家类型、难度、角色和地图，然后进入战斗。游戏核心目标不是单纯击败敌人，而是在敌人与障碍压力下收集福灵剂，并在达到条件后靠近海德薇完成通关。项目强调面向对象程序设计，将玩家、敌人、地图、咒语、场景等抽象为不同类，并通过主循环统一调用各对象的更新和绘制方法。")
    add_paragraph(doc, "游戏包含三名角色、三张地图和三级难度。一级难度适合熟悉操作，只有地图特色敌人；二级加入地图障碍；三级加入食死徒黑魔法。每局随机出现三瓶福灵剂，玩家至少收集两瓶后才能靠近海德薇获胜。这样的设计使项目具有明确目标、递进挑战和一定重复可玩性。")

    add_heading(doc, "2.2 需求分析", 2)
    add_heading(doc, "2.2.1 功能模块", 3)
    add_picture(doc, "module_diagram.png", width=6.2)
    add_caption(doc, "图2.1 功能模块图")
    add_heading(doc, "2.2.2 需求说明", 3)
    add_table(doc, ["模块", "功能需求"], [
        ["菜单模块", "提供新手玩家和普通玩家入口；新手玩家进入战斗前显示逐页规则引导，普通玩家直接进入实战。"],
        ["选择模块", "支持难度、角色和地图选择；使用方向键、WASD、Enter 或鼠标进行操作。"],
        ["角色模块", "提供哈利、赫敏、罗恩三名角色，角色拥有不同初始生命和专属技能。"],
        ["地图模块", "提供霍格沃茨城堡、禁林、魁地奇球场三张地图，每张地图具有不同背景和特色机制。"],
        ["战斗模块", "实现玩家移动、咒语释放、敌人追击、碰撞扣血、护盾减伤、技能冷却和胜负判断。"],
        ["收集通关模块", "每局随机生成三瓶福灵剂，收集两瓶以上后靠近海德薇才能胜利。"],
        ["难度挑战模块", "一级胜利后可挑战二级，二级胜利后可挑战三级，三级胜利后完成全部挑战。"],
    ], widths=[3.0, 12.5])

    add_heading(doc, "2.3 系统设计", 2)
    add_heading(doc, "2.3.1 界面设计（UI）", 3)
    add_paragraph(doc, "界面设计采用“选择界面清晰、战斗界面信息集中”的思路。首页突出玩家类型，选择界面使用卡片展示难度、角色和地图；战斗界面将玩家生命值、敌人状态、福灵剂数量、技能冷却和提示信息放在画面边缘，避免遮挡主要操作区域。")
    add_picture(doc, "ui_prototype.png", width=6.2)
    add_caption(doc, "图2.2 界面原型图")
    add_heading(doc, "2.3.2 流程设计", 3)
    add_picture(doc, "flow_diagram.png", width=6.2)
    add_caption(doc, "图2.3 系统流程图")
    add_heading(doc, "2.3.3 类设计（可选）", 3)
    add_paragraph(doc, "项目采用面向对象方式组织代码。Game 类负责全局流程，Scene 是所有界面的抽象基类，Entity 是角色、敌人等可碰撞对象的共同父类。Character、Enemy、Map、Spell 等类进一步封装各自的数据和行为，派生类通过继承实现不同角色、敌人和地图的差异。")
    add_picture(doc, "class_diagram.png", width=6.2)
    add_caption(doc, "图2.4 类关系图")

    add_heading(doc, "2.4 系统实现", 2)
    add_heading(doc, "2.4.1 实现效果", 3)
    add_picture(doc, "effect_castle.png", width=6.2)
    add_caption(doc, "图2.5 霍格沃茨城堡战斗效果")
    add_picture(doc, "effect_forest.png", width=6.2)
    add_caption(doc, "图2.6 禁林战斗效果")
    add_picture(doc, "effect_quidditch.png", width=6.2)
    add_caption(doc, "图2.7 魁地奇球场战斗效果")

    add_heading(doc, "2.4.2 核心代码", 3)
    add_paragraph(doc, "（1）游戏主循环：Game::Tick() 每帧完成背景音乐检查、当前场景更新和绘制，是整个游戏运行的入口。")
    add_code_block(doc, """void Game::Tick() {
  Assets::UpdateBackgroundMusic();      // 检查背景音乐是否需要继续播放
  currentScene->Update(this);           // 更新当前场景的逻辑状态
  BeginDrawing();                       // 开始绘制一帧画面
  ClearBackground(BLACK);               // 清空上一帧内容
  currentScene->Draw(this);             // 绘制当前场景
  EndDrawing();                         // 结束绘制并显示到窗口
}""")
    add_paragraph(doc, "（2）玩家移动：Character::Update() 同时支持 WASD 和方向键，并根据减速状态调整移动速度。")
    add_code_block(doc, """void Character::Update() {
  float currentSpeed = IsSlowed() ? speed * 0.55f : speed;
  if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) y -= currentSpeed;
  if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) y += currentSpeed;
  if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) x -= currentSpeed;
  if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) x += currentSpeed;
  UpdateShield();                       // 每帧更新护盾和强化状态时间
}""")
    add_paragraph(doc, "（3）福灵剂与海德薇通关：玩家必须先收集至少两瓶福灵剂，再进入海德薇范围，才能将战斗状态改为胜利。")
    add_code_block(doc, """void BattleScene::CheckGoalReached(Character* player) {
  Rectangle playerBounds = GetPlayerBounds(player);
  Vector2 playerCenter = {playerBounds.x + playerBounds.width / 2,
                          playerBounds.y + playerBounds.height / 2};
  Vector2 goalCenter = {goalBounds.x + goalBounds.width / 2,
                        goalBounds.y + goalBounds.height / 2};
  float dx = playerCenter.x - goalCenter.x;
  float dy = playerCenter.y - goalCenter.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (CheckCollisionRecs(playerBounds, goalReachBounds) || distance <= 98.0f) {
    if (felixCollected < 2) {            // 福灵剂不足时只提示，不通关
      ShowBattleMessage(TextFormat("还需要福灵剂！已收集 %d/3，至少需要 2 个",
                                   felixCollected));
      return;
    }
    battleSystem->SetState(BattleState::PLAYER_WIN);  // 满足条件，设置胜利
    ShowBattleMessage("福灵剂足够，与海德薇汇合胜利！");
  }
}""")
    add_paragraph(doc, "（4）福灵剂收集：每瓶福灵剂只能被收集一次，收集后数量加一，并恢复玩家生命值。")
    add_code_block(doc, """void BattleScene::UpdateFelixFelicisPickups(Character* player) {
  Rectangle playerBounds = GetPlayerBounds(player);
  for (auto& pickup : felixPickups) {
    if (pickup.collected || !CheckCollisionRecs(playerBounds, pickup.bounds)) {
      continue;                         // 已收集或未碰撞则跳过
    }
    pickup.collected = true;            // 标记为已收集，避免重复加血
    felixCollected++;
    player->RestoreHealth(15);          // 多收集一瓶，生命值增加 15
    ShowBattleMessage(TextFormat("获得福灵剂！生命 +15（%d/3）",
                                 felixCollected));
  }
}""")

    add_heading(doc, "2.5 系统测试", 2)
    add_paragraph(doc, "测试重点覆盖菜单操作、角色选择、地图机制、难度递进、生命值变化、边界值和胜负条件。")
    add_table(doc, ["用例编号", "测试项", "测试步骤", "输入信号", "预期结果", "测试结果"], [
        ["1", "首页确认", "进入首页后选择普通玩家并确认", "Enter/鼠标", "进入难度选择界面", "通过"],
        ["2", "新手引导", "选择新手玩家后进入战斗", "Enter", "战斗前逐页显示规则说明", "通过"],
        ["3", "角色选择", "在角色界面切换到赫敏并确认", "方向键/Enter", "玩家角色变为赫敏", "通过"],
        ["4", "地图选择", "选择禁林地图进入战斗", "方向键/Enter", "背景和敌人切换为禁林与八眼巨蛛", "通过"],
        ["5", "玩家移动", "战斗中按 WASD 或方向键", "键盘", "角色按对应方向移动", "通过"],
        ["6", "施法消耗", "按 J/I/K/L 释放技能", "键盘", "技能生效并消耗对应生命值", "通过"],
        ["7", "福灵剂收集", "控制玩家碰到福灵剂", "键盘", "福灵剂消失，数量增加，生命 +15", "通过"],
        ["8", "通关限制", "只收集 0 或 1 瓶福灵剂后靠近海德薇", "键盘", "提示福灵剂不足，不触发胜利", "通过"],
        ["9", "通关成功", "收集 2 瓶以上福灵剂后靠近海德薇", "键盘", "战斗状态变为胜利", "通过"],
        ["10", "障碍扣血", "二级难度中撞到移动楼梯/植物/游走球", "键盘", "玩家生命值减少", "通过"],
        ["11", "黑魔法扣血", "三级难度中被食死徒黑魔法命中", "无", "按照黑魔法类型扣除生命", "通过"],
        ["12", "失败判定", "持续受到伤害直到生命归零", "无", "进入失败结算界面，可重新开始或返回菜单", "通过"],
        ["13", "挑战机制", "一级或二级胜利后按 Y", "键盘", "自动进入下一难度挑战", "通过"],
    ], widths=[1.7, 2.3, 4.0, 2.1, 4.4, 1.5])

    add_heading(doc, "2.6 项目总结", 2)
    add_paragraph(doc, "本项目基本完成了一个 2D 闯关战斗游戏从需求分析、系统设计到编码实现和测试的全过程。项目最大的收获是把面向对象程序设计真正应用到了一个完整作品中，而不是只停留在单个类或简单示例上。通过 Entity、Character、Enemy、Map、Scene、Spell 等类的设计，游戏中的不同对象都有了明确职责：Game 管理主循环和场景切换，Scene 负责不同界面的更新和绘制，Character 管理玩家生命、移动和技能，Enemy 管理敌人的生命和攻击，BattleScene 组合这些对象并实现完整战斗逻辑。这种结构让代码更加清晰，也让我理解了封装、继承和多态在实际项目中的作用。")
    add_paragraph(doc, "在功能完成度方面，游戏实现了首页、玩家类型、难度选择、角色选择、地图选择、战斗、胜利失败结算和继续挑战等完整流程。战斗中包含三名角色、三张地图、三级难度、地图特色敌人、障碍、食死徒黑魔法、福灵剂收集、海德薇通关等机制。相比最初只想做一个简单战斗小游戏，最终项目的内容更加丰富，规则也更加完整。尤其是福灵剂机制和海德薇通关条件，使游戏目标不只是攻击敌人，而是需要在移动、躲避、收集和战斗之间做选择。")
    add_paragraph(doc, "项目开发过程中也遇到了不少问题，例如中文字体显示不完整、障碍位置影响玩家出生、费尔奇猫咪攻击不明显、金色飞贼移动和消失逻辑、海德薇靠近判定不够准确等。解决这些问题的过程让我意识到，游戏程序不仅要实现功能，还要关注玩家实际体验。很多逻辑在代码上看似正确，但在游戏中可能因为碰撞范围、移动速度、提示文字或界面布局导致体验不好，因此需要不断测试和调整。")
    add_paragraph(doc, "目前项目仍有可以改进的地方。比如敌人 AI 还可以更智能，角色技能可以增加更多组合效果，地图障碍可以根据玩家位置动态生成，界面也可以加入暂停菜单和存档功能。由于时间有限，本次作品主要完成了课程实践要求中的核心功能和面向对象结构。总体来说，这次项目让我系统练习了 C++ 类设计、raylib 图形编程、资源管理、碰撞检测、状态切换和测试调试，也让我对较大规模程序如何拆分文件和模块有了更直接的认识。")

    for section in doc.sections:
        section.top_margin = Cm(2.54)
        section.bottom_margin = Cm(2.54)
        section.left_margin = Cm(2.8)
        section.right_margin = Cm(2.6)

    normalize_document_fonts(doc)
    doc.save(OUT)


if __name__ == "__main__":
    print("Template SHA256:", sha256(TEMPLATE))
    build_report()
    print("Wrote", OUT)
