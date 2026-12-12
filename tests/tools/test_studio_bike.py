"""Local-only bike preview routes and two rendering banks."""
import io
import json
import os
from pathlib import Path
import shutil
import unittest

from tools.studio import bike

BASE = Path(os.environ.get("BOKTAI3_ROM", bike.HERE.parents[1] / "baserom.gba"))


class Request:
    def __init__(self, path, data=None):
        body = json.dumps(data).encode() if data is not None else b""
        self.path, self.headers = path, {"Content-Length": str(len(body))}
        self.rfile = io.BytesIO(body)
        self.sent = []

    def send(self, code, data, content_type="application/json"):
        self.sent.append((code, data, content_type))


class BikeTest(unittest.TestCase):
    def test_route_bounds(self):
        self.assertFalse(bike.route(Request("/api/bikes"), "GET"))
        for path in ("/api/bike/../../baserom.gba", "/api/bike/2203/bad.png"):
            req = Request(path)
            self.assertTrue(bike.route(req, "GET"))
            self.assertEqual(req.sent[0][0], 404)
        req = Request("/api/bike", "x" * 65536)
        self.assertTrue(bike.route(req, "POST"))
        self.assertEqual(req.rfile.tell(), 0)
        self.assertEqual(req.sent[0][0], 400)

    @unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
    def test_render_and_edit(self):
        from PIL import Image
        self.assertEqual(len(bike.catalog()["courses"]), 12)
        obj = Image.open(io.BytesIO(bike.object_art()))
        self.assertEqual(obj.size, (240, 64))
        for kind in range(5):
            self.assertIsNotNone(obj.crop((kind*48, 0, kind*48+48, 64)).getbbox())
        self.assertNotEqual(bike.art(2193, "day"), bike.art(2193, "night"))
        for key, width in ((2193, 39), (2218, 23)):
            img = Image.open(io.BytesIO(bike.art(key, "day")))
            self.assertEqual(img.size, (32*width, 320))
        self.assertEqual([r["id"] for r in bike.detail(2203)["scripts"]], [6322, 6292])
        self.assertFalse(bike.detail(2218)["scripts"])
        data = bike.detail(2193)["source"]
        data["events"].append(dict(x=250, y=13, kind=3))
        req = Request("/api/bike", data)
        self.assertTrue(bike.route(req, "POST"))
        code, response, _ = req.sent[0]
        self.assertEqual(code, 200)
        self.assertEqual(response["changes"][0]["id"], 2192)
        self.assertTrue(response["changes"][0]["redirected"])
        self.assertLess(len(json.dumps(response)), 2048)
        data["columns"][1] = 39
        req = Request("/api/bike", data)
        self.assertTrue(bike.route(req, "POST"))
        self.assertEqual(req.sent[0][0], 400)
