"""Convert a silent excerpt into a bounded sequence of baseline JPEG frames."""
import struct,subprocess,sys,pathlib
def pack(source,second,target,duration=7,zoom=1):
    height=int(168*zoom)//2*2
    for quality in (7,10,14,20):
        cmd=['ffmpeg','-v','error','-threads','2','-ss',str(second),'-i',source,'-an','-sn','-t',str(duration),'-filter_threads','1','-vf',f'fps=10,scale=400:{height}:force_original_aspect_ratio=increase,crop=400:168,eq=saturation=1.3:contrast=1.08,format=yuvj420p','-threads','1','-c:v','mjpeg','-q:v',str(quality),'-f','image2pipe','-']
        b=subprocess.check_output(cmd,timeout=180)
        frames=b.split(b'\xff\xd9')
        assert not frames.pop() and 20<=len(frames)<=150
        assert all(f.startswith(b'\xff\xd8') for f in frames)
        data=b'SCV1'+b''.join(struct.pack('<I',len(f)+2)+f+b'\xff\xd9' for f in frames)
        if len(data)<940000:
            pathlib.Path(target).write_bytes(data)
            return
    raise ValueError('clip too large')
if __name__=='__main__':pack(sys.argv[1],float(sys.argv[2]),sys.argv[3])
