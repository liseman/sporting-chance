"""Verify destination and extract only app0 for the existing Sporting Chance layout."""
from pathlib import Path
import sys
def extract(old, new):
    app = 0x10000
    end = 0x310000
    if len(old)<0x400000 or len(new)!=0x400000:
        raise ValueError("Incomplete flash image")
    if old[0x8000:0x9000]!=new[0x8000:0x9000] or old[0x8000:0x8002]!=b"\xaaP":
        raise ValueError("Partition table mismatch. No update written.")
    for image in old,new:
        if image[app]!=0xe9 or b'Sporting Chance' not in image[app:end] or b'api.open-meteo.com' not in image[app:end]:
            raise ValueError("This does not appear to be Sporting Chance.")
    return new[app:end]
if __name__=="__main__":
    backup,full,dest=map(Path,sys.argv[1:])
    dest.write_bytes(extract(backup.read_bytes(),full.read_bytes()))
