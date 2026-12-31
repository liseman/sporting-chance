"""Assemble the pinned Elecrow V3 Arduino sources in a separate library path."""
import hashlib
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1] / 'build' / 'demo-libraries'
BASE = 'https://raw.githubusercontent.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/5091413eb21200264c2b025078154f27944eac24/example/V3.0/Arduino/libraries/'
ARCHIVES = {
    'LovyanGFX': ('lovyan03/LovyanGFX-1.2.21.zip', '66c25ab423252e8bf26196ddd2ff1744dd9a138ae830ca6016fe33ccccbb45a5'),
    'lvgl': ('lvgl/lvgl-9.1.0.zip', '4fc76b4ef1d1354bd83536512ed9f70b61d1d5204bf08aa5fbcca328d1e2f0e6'),
}
VENDOR = {
    'LovyanGFX/src/lgfx/internal/alloca.h': 'faed2de8dd7bdd802f20395a84cde0c3eb543f144ea3931923529351a9785140',
    'LovyanGFX/src/lgfx/v1/platforms/esp32s3/Bus_RGB.cpp': '5e0bd35490f401970a2b4fdfb22d0be857cd52b2ed0eabcfecd0db9557c280a8',
    'LovyanGFX/src/lgfx/v1/platforms/esp32s3/Bus_RGB.hpp': '540c458c5b2ae7165d9beddabfd34ca50766ded4d9e4fae59ae125bd35fc170f',
    'PCA9557/README.md': 'f6ea77de8b239857f211d37e08395e63285ac8d8654041ed60c09700ba6f31f6',
    'PCA9557/keywords.txt': 'bf04e84708d0f09acf9c74798a37a75c0039f5b97e4c49b52768594d3ae763f3',
    'PCA9557/library.properties': '021dc2823905b013361ca6ef906657a80af147d450a1714844db5fc3b3e6e73c',
    'PCA9557/src/PCA9557.cpp': 'af0de02132ee259666b697c502baf4d663f56e3b31fe6e8d6f7225a5c4189f78',
    'PCA9557/src/PCA9557.h': '86049a668d3268cde4f2f49bde79f03ad19624018a73b729cba5a0454677718e',
    'gt911-arduino-main/.gitignore': '4ab38e1aa1137d00bd66e5edf85e8ebff016a8b75edd9e059005cbb25fbd56be',
    'gt911-arduino-main/LICENSE': 'c71d239df91726fc519c6eb72d318ec65820627232b2f796219e87dcf35d0ab4',
    'gt911-arduino-main/README.md': '9d710132c9c00458c147f3815f12337564c87dc2f099f39f11ffc72e1f51a48a',
    'gt911-arduino-main/TAMC_GT911.cpp': '95491fbfaf7e6b930d93891af4a4e2f96e98bbd522d0bc545295c0b3c76a3a93',
    'gt911-arduino-main/TAMC_GT911.h': '4b36c4aa9e015e8cde4da8a3e23ae0db8820d9864a58be0402b90884c4db4570',
    'gt911-arduino-main/library.properties': '6ad37b34ffaa89a6d693e35778a1c56d475177821b8440460957be4ece98c64a',
    'lv_conf.h': 'f25b605fea3fcb7aa1502f533d6fb457206b05d34688997cb0b76655369e8c90',
}


def fetch(url, dest, digest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['curl', '-fsSL', '--retry', '3', url, '-o', str(dest)], check=True)
    if hashlib.sha256(dest.read_bytes()).hexdigest() != digest:
        raise ValueError('Checksum mismatch for ' + url)


def install():
    ROOT.parent.mkdir(exist_ok=True)
    if ROOT.exists():
        raise SystemExit('Move the existing directory before rebuilding ' + str(ROOT))
    with TemporaryDirectory(dir=ROOT.parent) as tmp:
        archive = Path(tmp) / 'lib.zip'
        staged = Path(tmp) / 'libs'
        for name, (url, digest) in ARCHIVES.items():
            fetch('https://downloads.arduino.cc/libraries/github.com/' + url, archive, digest)
            with ZipFile(archive) as z:
                for item in z.namelist():
                    path = item.partition('/')[2]
                    if item.endswith('/') or not (path.startswith('src/') or path in ('library.properties', 'lvgl.h')):
                        continue
                    dest = staged / name / path
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    dest.write_bytes(z.read(item))
        for name, digest in VENDOR.items():
            fetch(BASE + name, staged / name, digest)
        staged.rename(ROOT)
    print('Installed Elecrow display libraries in', ROOT)


if __name__ == '__main__':
    install()
