"""Compile the production touch handlers against a fake clock and command recorder."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path("components/desk_panel")


def method(file, name, return_type="void"):
    source = (root / file).read_text()
    start = source.index(return_type + " " + name + "(")
    return source[start:source.index("\n}", start) + 2].replace(name, name.split("::")[1], 1)


with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    (tmp / "menu.inc").write_text("\n".join([
        method("power_menu.cpp", "DeskTile::show_menu"),
        method("power_menu.cpp", "DeskTile::tap_menu"),
        method("power_menu.cpp", "DeskTile::tick_menu"),
        method("desk_tile.cpp", "DeskTile::on_tap"),
        method("desk_tile.cpp", "DeskTile::auto_index", "int"),
    ]))
    (tmp / "card.inc").write_text(method("confirm_card.cpp", "ConfirmCard::on_tap"))
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Werror",
                    *os.environ.get("CXXFLAGS", "").split(), "-I", root, "-I", tmp,
                    "tests/test_taps.cpp", root / "model.cpp", "-o", tmp / "taps"], check=True)
    subprocess.run([tmp / "taps"], check=True)
