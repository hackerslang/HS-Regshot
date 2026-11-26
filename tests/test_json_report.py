"""Run from a Visual Studio Developer Command Prompt: python tests/test_json_report.py"""

import json
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class JsonReportTests(unittest.TestCase):
	def test_report_and_existing_file(self):
		with tempfile.TemporaryDirectory() as temporary:
			directory = Path(temporary)
			executable = directory / "json_report_test.exe"
			subprocess.run(
				["cl", "/nologo", "/utf-8", "/Gy", "/D_UNICODE", "/DUNICODE",
				 "/I" + str(ROOT / "HackerslangsRegShot"),
				 str(ROOT / "HackerslangsRegShot" / "output.c"),
				 str(ROOT / "tests" / "json_report_test.c"),
				 "/Fe:" + str(executable), "/link", "/OPT:REF"],
				cwd=directory, check=True,
			)
			report = directory / "report.json"
			subprocess.run([executable, report], check=True)
			data = json.loads(report.read_text(encoding="utf-8"))
			self.assertEqual(data["comment"], 'comment\r\n"\\\x01')
			self.assertEqual(data["shots"][0]["computer"], 'PC "one"')
			self.assertEqual(data["shots"][0]["username"], "user\\name")
			self.assertEqual(data["shots"][0]["date_time"], "2024-01-02 00:00:00")
			self.assertIsNone(data["shots"][1]["computer"])
			self.assertEqual(data["shots"][1]["username"], "é😀")
			self.assertEqual(data["total_changes"], 2)
			self.assertEqual(data["changes"]["values_modified"], {
				"count": 1, "entries": [{"lines": ["old\nvalue", "new\tvalue é😀"]}]
			})
			self.assertEqual(data["changes"]["files_added"], {
				"count": 1, "entries": [{"lines": ['C:\\test\\"file"']}]
			})
			self.assertEqual(data["changes"]["keys_deleted"], {"count": 0, "entries": []})
			original = report.read_bytes()
			self.assertEqual(subprocess.run([executable, report]).returncode, 2)
			self.assertEqual(report.read_bytes(), original)


if __name__ == "__main__":
	unittest.main()
