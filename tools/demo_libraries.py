"""Assemble the pinned Elecrow V3 Arduino sources in a separate library path."""
import hashlib
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1] / 'build' / 'demo-libraries'
BASE = 'https://raw.githubusercontent.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/5091413eb21200264c2b025078154f27944eac24/example/V1.0_and_V2.0/Arduino/arduino_code/Arduino_7inch/V3.0/libraries/'
ARCHIVES = {
    'LovyanGFX': ('lovyan03/LovyanGFX-1.1.8.zip', 'ed4dd4eb961207194f8d0951ea55b0c6693c6f336ba687fa9fd6c79449c1f100'),
    'lvgl': ('lvgl/lvgl-8.3.3.zip', 'd6946e432ee0ed51ef3005319c7ec98fd2d9d2717c9a3263db772facb3e85da9'),
}
VENDOR = {
    'PCA9557/library.properties': '021dc2823905b013361ca6ef906657a80af147d450a1714844db5fc3b3e6e73c',
    'PCA9557/src/PCA9557.cpp': 'af0de02132ee259666b697c502baf4d663f56e3b31fe6e8d6f7225a5c4189f78',
    'PCA9557/src/PCA9557.h': '86049a668d3268cde4f2f49bde79f03ad19624018a73b729cba5a0454677718e',
    'gt911-arduino-main/TAMC_GT911.cpp': '95491fbfaf7e6b930d93891af4a4e2f96e98bbd522d0bc545295c0b3c76a3a93',
    'gt911-arduino-main/TAMC_GT911.h': '4b36c4aa9e015e8cde4da8a3e23ae0db8820d9864a58be0402b90884c4db4570',
    'gt911-arduino-main/library.properties': '6ad37b34ffaa89a6d693e35778a1c56d475177821b8440460957be4ece98c64a',
    'lv_conf.h': 'fa008aa1fc519bfefd7a8ebc0720b3cb2aebd892b5553c359dd8c1dd9d5269e3',
    'lvgl/library.properties': '51cf6b99b46a309130b147df3c5ded45db8ce2067798aac25229fbf5835b0797',
    'lvgl/lv_conf.h': 'f449d751e14894098c611197bfc3dc7b614c23b04cdbd488514c187e9ba9ff87',
    'lvgl/lvgl.h': '4ab91b6cb8ebc5d3023c77f315f3e7d348e281c419aa4edccc55c1a5c9633450',
    'lvgl/src/demos/music/lv_demo_music.c': '6004518f498fa363587644608e4aa8035ed9f4b507bdd86cf81126a20b9f3f91',
    'lvgl/src/demos/widgets/lv_demo_widgets.c': '6b97c1d77fa3a48b2e1128f035ddb36bb27692dc7e3e78ca137919f3287e093c',
    'lvgl/src/draw/nxp_pxp/lv_gpu_nxp_pxp.c': '84b098a82e66728aa9f126de649e502a0f83d934f2f9e1569e2087cc803f060c',
    'lvgl/src/draw/nxp_pxp/lv_gpu_nxp_pxp.h': '39e8ed7680c23027d61440cd4c8847e8900db52a41ad7dacbfc5a2f361ef063f',
    'lvgl/src/draw/nxp_pxp/lv_gpu_nxp_pxp_osa.c': 'b0ade7cd58dc7e4d050ed023b6598b1b36b8276bf744aa7018ea0185faaa4d9c',
    'lvgl/src/draw/nxp_pxp/lv_gpu_nxp_pxp_osa.h': 'b26017738ef81b80b7932551604ef790b6232fc88708eaf15de1d58c06d0e2f7',
    'lvgl/src/draw/nxp_vglite/lv_gpu_nxp_vglite.c': '94f1ef66fcfc6cb7ce89fdce7c2ab04d32000e424ef94d14c47387b59c51afdb',
    'lvgl/src/draw/nxp_vglite/lv_gpu_nxp_vglite.h': 'ff5e0e6dd527fbba52a7fa08674ae64e42241d888576b916ff410c4654da8519',
    'lvgl/src/eps32s3/liblvgl-3.a': '1c745bd4c2798df4bef663574da1b0bf56ddf549d9e3ae63699af47e2dfb439b',
    'lvgl/src/examples/anim/lv_example_anim.h': 'c78387596f57ecffb6938bdddda16cac4503487b32d0f82fce9c6c8ae4aa928d',
    'lvgl/src/examples/anim/lv_example_anim_4.c': 'f423b1ce1221a8b108e0dd353afd47d92ebe7b4fc264a7b5690518b7a2db3114',
    'lvgl/src/examples/assets/dowm.c': '629368f07757d901d40373bd5fc8b75f555cddeacc304781b42ab690aa63496e',
    'lvgl/src/examples/assets/dowm.png': '22204fafa9db04fe1098af7715d0c8f76df89e0559bbe1dfff4763f176352efc',
    'lvgl/src/examples/assets/dowmblack.c': 'aabe579bc5fac9d27dcc8a5df3518c665dac4b3ea09eaf31f491d16ab6f958fd',
    'lvgl/src/examples/assets/dowmblack.png': '54458964e2d57b58bc0b0d5ded599ba59a6ba766235d7a276d2135af8f5ce848',
    'lvgl/src/examples/assets/off.png': 'd16dcf062d5fd0bbd5d38143f6ce50d9857a53ccb6b3714f150a9a59a2176eb9',
    'lvgl/src/examples/assets/offpic.c': 'ffb8a933b199e24ca07b8a5453f11a674fc917a01368113fa513e9c65733ae5d',
    'lvgl/src/examples/assets/on.png': 'cfea7a5308a63cb812f8391921ecb7251fafd8da887e848fd8ab80ebdc9cbbea',
    'lvgl/src/examples/assets/onpic.c': 'a27c7156d6a79a6f618e89908a8250fa79624c5e2603e37d1528c5669a46799f',
    'lvgl/src/examples/assets/toppic.c': '4fc82df1b2d3d58b2edf013a6c1be101f743a816e43a9be0567016156fa2e34a',
    'lvgl/src/examples/assets/toppic.png': '27989e7259fe7cd1175da5fadd9af88d4a42c023dbf07c9567bd3165587eaa09',
    'lvgl/src/examples/assets/two.c': '5cdb0ae7c0fcf609813f5bb4efb5f6ee55d053fa90cc08b3ff9e82af0d4abcde',
    'lvgl/src/examples/examples.mk': '8499b436935cc83d799e27f79a62cb156594b9c400b8749ddce883368c2fc5a1',
    'lvgl/src/examples/libs/freetype/arial.ttf': '82afb35eda3a52edb10106bcc04af93646384421ded538d38792c1444d816022',
    'lvgl/src/examples/widgets/bar/lv_example_bar_2.c': 'aec6165bfe5413933804e834f4772d4cfae8cf520868159414cd178b73719d7a',
    'lvgl/src/extra/extra.mk': '31d2ba8f903920a66fcf81b52f2e97580e891aaa0feb97b14b19f2fb9c5c71bf',
    'lvgl/src/gpu/lv_gpu.mk': 'cefb78b339e1496d129ed1e116a020935a073e02f515c66c5cd6f50d140d7411',
}


def fetch(url, dest, digest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['curl', '-fsSL', '--retry', '3', url, '-o', str(dest)], check=True)
    if hashlib.sha256(dest.read_bytes()).hexdigest() != digest:
        raise ValueError('Checksum mismatch for ' + url)


def install():
    files = json.loads(Path(__file__).with_name("factory_files.json").read_text())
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
                    if item.endswith('/'):
                        continue
                    path = item.partition('/')[2]
                    if name == 'lvgl' and path.startswith(('demos/', 'examples/')):
                        path = 'src/' + path
                    key = name + '/' + path
                    if key not in files or key in VENDOR:
                        continue
                    dest = staged / key
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    dest.write_bytes(z.read(item))
        for name, digest in VENDOR.items():
            fetch(BASE + name, staged / name, digest)
        for path, digest in files.items():
            if hashlib.sha256((staged / path).read_bytes()).hexdigest() != digest:
                raise ValueError('Factory source mismatch in ' + path)
        staged.rename(ROOT)
    print('Installed Elecrow display libraries in', ROOT)


if __name__ == '__main__':
    install()
