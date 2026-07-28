from pathlib import Path
from PIL import Image, ImageDraw, ImageFont


ROOT = Path("/Users/liujiayingmac/Documents/Game")
OUT = ROOT / "UML类设计图-标准版.png"
FONT_PATH = ROOT / "HarryPotterGame_Teacher_Code/assets/fonts/chinese.ttf"

W, H = 3000, 2100
BG = (248, 251, 253)
LINE = (35, 63, 92)
FILL = (255, 255, 255)
HEADER = (225, 239, 249)
NOTE = (255, 251, 226)
TEXT = (15, 35, 55)

title_font = ImageFont.truetype(str(FONT_PATH), 54)
class_font = ImageFont.truetype(str(FONT_PATH), 28)
text_font = ImageFont.truetype(str(FONT_PATH), 22)
note_font = ImageFont.truetype(str(FONT_PATH), 20)


def center(draw, rect, text, font, fill=TEXT):
    x1, y1, x2, y2 = rect
    w = draw.textlength(text, font=font)
    draw.text((x1 + (x2 - x1 - w) / 2, y1 + (y2 - y1 - font.size) / 2 - 3), text, font=font, fill=fill)


def uml_class(draw, x, y, w, title, attrs, methods):
    line_h = 31
    title_h = 54
    attr_h = max(46, len(attrs) * line_h + 20)
    method_h = max(46, len(methods) * line_h + 20)
    h = title_h + attr_h + method_h
    draw.rectangle((x, y, x + w, y + h), fill=FILL, outline=LINE, width=3)
    draw.rectangle((x, y, x + w, y + title_h), fill=HEADER, outline=LINE, width=3)
    draw.line((x, y + title_h, x + w, y + title_h), fill=LINE, width=3)
    draw.line((x, y + title_h + attr_h, x + w, y + title_h + attr_h), fill=LINE, width=3)
    center(draw, (x, y, x + w, y + title_h), title, class_font)
    yy = y + title_h + 10
    for item in attrs:
        draw.text((x + 18, yy), item, font=text_font, fill=TEXT)
        yy += line_h
    yy = y + title_h + attr_h + 10
    for item in methods:
        draw.text((x + 18, yy), item, font=text_font, fill=TEXT)
        yy += line_h
    return {"x": x, "y": y, "w": w, "h": h, "l": x, "r": x + w, "t": y, "b": y + h, "cx": x + w / 2, "cy": y + h / 2}


def hollow_triangle(draw, x, y):
    s = 24
    pts = [(x, y), (x - s, y + 34), (x + s, y + 34)]
    draw.polygon(pts, fill=BG, outline=LINE)
    draw.line((pts[1], pts[2]), fill=LINE, width=3)


def inheritance_tree(draw, parent, children, bus_y=None):
    if bus_y is None:
        bus_y = parent["b"] + 58
    px = parent["cx"]
    draw.line((px, parent["b"], px, bus_y), fill=LINE, width=3)
    hollow_triangle(draw, px, parent["b"])
    min_x = min(c["cx"] for c in children)
    max_x = max(c["cx"] for c in children)
    draw.line((min_x, bus_y, max_x, bus_y), fill=LINE, width=3)
    for child in children:
        draw.line((child["cx"], bus_y, child["cx"], child["t"]), fill=LINE, width=3)


def inheritance_single(draw, child, parent):
    x = child["cx"]
    bus_y = parent["b"] + 46
    draw.line((x, child["t"], x, bus_y), fill=LINE, width=3)
    draw.line((x, bus_y, parent["cx"], bus_y), fill=LINE, width=3)
    draw.line((parent["cx"], bus_y, parent["cx"], parent["b"]), fill=LINE, width=3)
    hollow_triangle(draw, parent["cx"], parent["b"])


def composition(draw, left, right, label):
    y = (left["cy"] + right["cy"]) / 2
    start = (left["r"], y)
    end = (right["l"], y)
    draw.line((start, end), fill=LINE, width=3)
    s = 18
    x, yy = start
    diamond = [(x, yy), (x + s, yy - s), (x + 2 * s, yy), (x + s, yy + s)]
    draw.polygon(diamond, fill=LINE, outline=LINE)
    mx = (start[0] + end[0]) / 2
    draw.rectangle((mx - 8, y - 28, mx + draw.textlength(label, font=note_font) + 8, y + 4), fill=BG)
    draw.text((mx, y - 26), label, font=note_font, fill=TEXT)



def composition_bottom(draw, whole, part, label):
    y = max(whole["b"], part["b"]) + 42
    start = (whole["cx"], whole["b"])
    end = (part["cx"], part["b"])
    draw.line((start, (start[0], y)), fill=LINE, width=3)
    draw.line(((start[0], y), (end[0], y)), fill=LINE, width=3)
    draw.line(((end[0], y), end), fill=LINE, width=3)
    size = 18
    x, yy = start
    diamond = [(x, yy), (x - size, yy + size), (x, yy + 2 * size), (x + size, yy + size)]
    draw.polygon(diamond, fill=LINE, outline=LINE)
    mx = (start[0] + end[0]) / 2
    draw.rectangle((mx - 8, y - 28, mx + draw.textlength(label, font=note_font) + 8, y + 4), fill=BG)
    draw.text((mx, y - 26), label, font=note_font, fill=TEXT)

def note_box(draw, x, y, w, lines):
    line_h = 29
    h = 28 + len(lines) * line_h
    draw.rectangle((x, y, x + w, y + h), fill=NOTE, outline=(145, 130, 73), width=2)
    fold = 28
    draw.line((x + w - fold, y, x + w - fold, y + fold), fill=(145, 130, 73), width=2)
    draw.line((x + w - fold, y + fold, x + w, y + fold), fill=(145, 130, 73), width=2)
    yy = y + 16
    for line in lines:
        draw.text((x + 18, yy), line, font=note_font, fill=TEXT)
        yy += line_h


def main():
    img = Image.new("RGB", (W, H), BG)
    draw = ImageDraw.Draw(img)
    draw.text((90, 50), "图2.4 类设计图（标准 UML 类图）", font=title_font, fill=TEXT)
    draw.line((90, 128, W - 90, 128), fill=(115, 151, 184), width=4)

    game = uml_class(draw, 900, 165, 540, "Game", [
        "- currentScene: Scene*",
        "- player: Character*",
        "- currentMap: Map*",
        "- enemy: Enemy*",
        "- battleSystem: BattleSystem*",
        "- difficulty: Difficulty",
    ], [
        "+ Run(): void",
        "+ Tick(): void",
        "+ ChangeScene(type): void",
        "- CreateScene(type): Scene*",
    ])
    battle_system = uml_class(draw, 1600, 190, 500, "BattleSystem", [
        "- player: Character*",
        "- enemy: Enemy*",
        "- state: BattleState",
    ], [
        "+ Update(): void",
        "+ SetState(state): void",
        "+ GetState(): BattleState",
    ])
    composition_bottom(draw, game, battle_system, "battleSystem 1")
    note_box(draw, 2200, 190, 610, [
        "Game 组合/持有：",
        "1 currentScene: Scene*",
        "1 player: Character*",
        "1 currentMap: Map*",
        "1 enemy: Enemy*",
        "1 battleSystem: BattleSystem*",
    ])

    scene = uml_class(draw, 120, 600, 440, "«abstract» Scene", [], [
        "+ Update(game: Game*): void",
        "+ Draw(game: Game*): void",
    ])
    scene_children = uml_class(draw, 100, 930, 520, "Concrete Scenes", [
        "- selected: int",
        "- battleSystem: BattleSystem*",
        "- 包含菜单/难度/角色/地图/战斗场景",
        "- projectiles: vector<Projectile*>",
    ], [
        "+ Update(game: Game*): void",
        "+ Draw(game: Game*): void",
        "- CheckGoalReached(player): void",
    ])
    inheritance_single(draw, scene_children, scene)

    entity = uml_class(draw, 950, 650, 450, "Entity", [
        "# x: float",
        "# y: float",
        "# width: float",
        "# height: float",
    ], [
        "+ Update(): void",
        "+ Draw(): void",
        "+ Move(dx, dy): void",
        "+ CheckCollision(other): bool",
    ])
    character = uml_class(draw, 740, 1080, 460, "Character", [
        "# name: string",
        "# hp: int",
        "# speed: float",
        "# shieldActive: bool",
    ], [
        "+ Update(): void",
        "+ TakeDamage(damage): void",
        "+ UseMagic(amount): bool",
        "+ RestoreHealth(amount): void",
    ])
    enemy = uml_class(draw, 1280, 1080, 460, "Enemy", [
        "# name: string",
        "# hp: int",
        "# attack: int",
        "# attackRange: float",
    ], [
        "+ Update(player): void",
        "+ Attack(player): void",
        "+ MoveToward(x, y): void",
        "+ IsDead(): bool",
    ])
    projectile = uml_class(draw, 1820, 1080, 460, "Projectile", [
        "- dx: float",
        "- dy: float",
        "- damage: int",
        "- active: bool",
    ], [
        "+ Update(): void",
        "+ Draw(): void",
        "+ CheckHit(enemy): bool",
        "+ IsActive(): bool",
    ])
    inheritance_tree(draw, entity, [character, enemy, projectile], bus_y=1000)

    players = uml_class(draw, 720, 1580, 500, "Harry / Hermione / Ron", [], [
        "+ Harry()",
        "+ Hermione()",
        "+ Ron()",
    ])
    enemies = uml_class(draw, 1260, 1580, 610, "Filch / Acromantula / Dementor / DeathEater", [], [
        "+ Attack(player): void",
        "+ 特化不同地图敌人行为",
    ])
    inheritance_single(draw, players, character)
    inheritance_single(draw, enemies, enemy)

    map_cls = uml_class(draw, 2380, 600, 420, "Map", [
        "# name: string",
    ], [
        "+ GetName(): string",
    ])
    maps = uml_class(draw, 2330, 930, 520, "Concrete Maps", [], [
        "+ GetName(): string",
        "+ Hogwarts / Forest / Quidditch",
        "+ 对应不同地图背景",
    ])
    inheritance_single(draw, maps, map_cls)

    spell = uml_class(draw, 2360, 1220, 470, "«abstract» Spell", [
        "# name: string",
        "# damage: int",
        "# magicCost: int",
    ], [
        "+ Cast(caster, target): Projectile*",
        "+ GetDamage(): int",
    ])
    spells = uml_class(draw, 2360, 1580, 470, "Expelliarmus / Incendio / Protego", [], [
        "+ Cast(caster, target): Projectile*",
        "+ 生成或触发咒语效果",
    ])
    inheritance_single(draw, spells, spell)

    note_box(draw, 120, 1580, 430, [
        "UML 符号说明：",
        "+ public",
        "- private",
        "# protected",
        "空心三角箭头：继承",
        "实心菱形：组合",
    ])
    draw.text((90, 2035), "说明：为保证报告可读性，本图保留核心类和主要继承/组合关系；BattleScene 内部的障碍、福灵剂、黑魔法等结构体作为战斗场景的内部数据未全部展开。", font=note_font, fill=(55, 80, 105))

    img.save(OUT)
    print(OUT)


if __name__ == "__main__":
    main()
