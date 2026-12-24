"""Render a seven-second Ada interaction study from the native test poses."""
from pathlib import Path
import subprocess as sp
import os
from hashlib import sha256

root = Path(__file__).resolve().parents[1]
work = root/'Dist'/'ada-lovedog'
work.mkdir(exist_ok=True, parents=True)
binary = work/'painter'
width, height = 768, 432


def run(*args,**options):
    return sp.run(args,cwd=root,check=True,**options)


def movie():
    run(os.getenv('CXX','c++'),'-O3','-std=c++17','-pthread','tools/preview.cpp','-o',binary)
    run('node','tools/ada.mjs',work,str(width),'3')
    renderer = (root/'tools/preview.cpp').read_bytes()
    for i in range(105):
        frame=work/f'{i:03d}.png'
        key=frame.with_suffix('.sha256')
        digest=sha256(renderer + frame.with_suffix('.scene').read_bytes()).hexdigest()
        if frame.exists() and key.exists() and key.read_text()==digest:
            continue
        pixels=run(binary,frame.with_suffix('.scene'),stdout=sp.PIPE).stdout
        run('ffmpeg','-y','-loglevel','error','-f','rawvideo','-s',f'{width}x{height}','-pix_fmt','rgb24',
            '-i','-','-frames:v','1',work/'next.png',input=pixels)
        (work/'next.png').replace(frame)
        key.write_text(digest)
        if i%15==0:
            print(i,flush=True)
    audio=('[1:a]volume=.43,afade=t=in:d=0.3,afade=t=out:st=6.2:d=0.8[bed];'
           '[2:a]volume=.49,adelay=3800:all=1[pet];[bed][pet]amix=inputs=2:duration=first:normalize=0[mix]')
    run('ffmpeg','-y','-v','error','-framerate','15','-i',work/'%03d.png','-t','7','-i',
        'Content/Audio/music_coney_b.wav','-i','Content/Audio/dog.wav',
        '-filter_complex',audio,'-map','0:v','-map','[mix]','-c:v','libx264','-crf','16',
        '-pix_fmt','yuv420p','-c:a','aac','-b:a','192k','-movflags','+faststart',
        '-metadata','title=Ada • Snazzikopia • Animated pose study','Previews/Ada.mp4')


if __name__=='__main__':
    movie()
