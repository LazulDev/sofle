"""Prepare the native preview dependencies in an empty directory."""

from pathlib import Path
import subprocess
import sys

import yaml


def clone_project(manifest_path, name):
    manifest = yaml.safe_load(manifest_path.read_text())["manifest"]
    project = next(project for project in manifest["projects"] if project["name"] == name)
    remotes = {remote["name"]: remote["url-base"] for remote in manifest["remotes"]}
    url = f"{remotes[project['remote']]}/{name}"
    subprocess.run(["git", "clone", "--depth=1", "--branch", project["revision"], url, name],
                   check=True)


root = Path(__file__).resolve().parents[2]
clone_project(root / "config/west.yml", "zmk")
clone_project(Path("zmk/app/west.yml"), "zephyr")
subprocess.run(["west", "init", "-l", "zephyr"], check=True)
subprocess.run(["west", "update", "lvgl"], check=True)
subprocess.run([sys.executable, "-m", "pip", "install", "-r",
                "zephyr/scripts/requirements-base.txt"], check=True)
