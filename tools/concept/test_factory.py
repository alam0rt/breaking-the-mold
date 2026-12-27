import tempfile
import unittest
from pathlib import Path
from PIL import Image, ImageDraw
from factory import export, graph


class TestFactory(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name)

    def test_cutout(self):
        a = Image.new("RGB", (100, 60), "lime")
        d = ImageDraw.Draw(a)
        d.rectangle((10, 10, 89, 49), "brown")
        d.rectangle((40, 20, 60, 40), (104, 175, 103))
        d.point((5, 5), "white")
        a.save(self.path / "master.png")
        a.resize((400, 240)).save(self.path / "4x.png")
        for motion in ["bob", "blink"]:
            export(self.path, dict(mode="platform", motion=motion, width=80))
            with Image.open(self.path / "game.png") as im:
                self.assertEqual(im.size, (80, 40))
                self.assertEqual(im.getpixel((40, 20))[3], 255)
            with Image.open(self.path / "sheet.png") as im:
                self.assertEqual(im.size, (640, 44))
            with Image.open(self.path / "preview.gif") as im:
                self.assertTrue(im.is_animated)
            with Image.open(self.path / "cutout-4x.png") as im:
                self.assertEqual(im.size, (320, 160))

    def test_backdrop(self):
        for f in ("master", "2"):
            Image.new("RGB", (512, 512), "navy").save(self.path / f"{f}.png")
        export(self.path, dict(mode="backdrop"))
        with Image.open(self.path / "game.png") as im:
            self.assertEqual(im.size, (320, 256))

    def test_workflows(self):
        for m in ("platform", "backdrop"):
            g = graph(m)
            for n in g.values():
                for v in n["inputs"].values():
                    if isinstance(v, list):
                        self.assertIn(v[0], g)
            self.assertEqual(g["24"]["class_type"], "SaveImage")

    def test_upscale(self):
        import factory
        from unittest.mock import patch

        def run(folder, graph, outputs):
            self.assertEqual(graph["23"]["inputs"]["image"], ["3", 0])
            Image.new("RGB", (48, 32), "brown").save(folder / "rgb.png")

        sprite = Image.new("RGBA", (12, 8))
        sprite.paste("brown", (2, 2, 9, 7))
        with patch.object(factory, "OUT", self.path), patch.object(
            factory, "upload", return_value="test.png"
        ), patch.object(factory, "execute", side_effect=run):
            folder = self.path / factory.upscale(sprite, 10, True)
        for n in (4, 10):
            with Image.open(folder / f"{n}x.png") as im:
                self.assertEqual(im.size, (12 * n, 8 * n))
                self.assertEqual(im.getpixel((0, 0))[3], 0)
                self.assertEqual(im.getpixel((5 * n, 4 * n))[3], 255)
