"""Render a whole Snazzikopia front-seat reference pass on Linux with Mesa.
Requires g++, libEGL, libGL, Node and FFmpeg. The Unreal build is independent.
"""
from pathlib import Path
import subprocess as sp
import os

root = Path(__file__).resolve().parents[1]
out = root / 'Dist' / 'pass-960'
out.mkdir(parents=True, exist_ok=True)
binary = out / 'camera'
geometry = out / 'ride.scene'
dest = root / 'Previews' / 'Cyclone.mp4'
fps, width, height = 24, 960, 540


def run(*args):
    sp.run(args, check=True, cwd=root)


def render():
    run(os.environ.get('CXX', 'c++'), '-std=c++17', '-O3', '-pthread', 'tools/ride.cpp',
        '-o', binary, '-l:libEGL.so.1', '-l:libGL.so.1')
    run('node', 'tools/ride.mjs',geometry,str(fps),str(width))
    parts = []
    for start in range(0,110,10):
        video = out/f'part-{start:03d}.mp4'
        parts.append(f"file '{video.name}'")
        if video.is_file() and video.stat().st_mtime_ns > max((root/f).stat().st_mtime_ns for f in
                ['Content/Data/City.json','tools/ride.cpp','tools/ride.mjs']):
            continue
        with sp.Popen([binary,geometry,str(fps*start),str(fps*(start+10))],stdout=sp.PIPE,cwd=root) as camera:
            sp.run(['ffmpeg','-v','error','-y','-f','rawvideo','-s',f'{width}x{height}','-pix_fmt','rgb24',
                    '-framerate',str(fps),'-i','-','-pix_fmt','yuv420p','-c:v','libx264','-preset','veryfast',
                    '-threads','4','-crf','18',out/'part.mp4'],check=True,stdin=camera.stdout)
            if camera.wait()!=0:
                raise RuntimeError('The route preview failed to render')
        (out/'part.mp4').replace(video)
    (out/'reel.txt').write_text('\n'.join(parts)+'\n')
    # Blend the two Sound effects around the lift and the brake section.
    # Both are taken from the same edited loop files as the native cue.
    audio=("[1:a]volume='0.12+0.40*min(1,max(0,min((t-11)/2,(34-t)/1.7)))':eval=frame[chain];"
           "[2:a]volume='0.12+0.58*min(1,max(0,min((t-32)/3,(104-t)/2.8)))':eval=frame[coast];"
           "[3:a]volume=0.30,adelay=7200:all=1,afade=t=out:st=106:d=4[music];"
           "[4:a]volume=0.48[gate];"
           "[chain][coast][music][gate]amix=inputs=4:normalize=0,alimiter=limit=0.89:level=0,"
           "afade=t=in:d=0.15,afade=t=out:st=108.8:d=1.2[mix]")
    run('ffmpeg','-y','-v','error','-f','concat','-i',out/'reel.txt',
        '-stream_loop','-1','-i','Content/Audio/lift.wav',
        '-stream_loop','-1','-i','Content/Audio/coast.wav',
        '-i','Content/Audio/music_coney.wav','-i','Content/Audio/gate.wav',
        '-filter_complex',audio,'-map','0:v','-map','[mix]','-t','110','-movflags','+faststart',
        '-c:v','copy','-c:a','aac','-b:a','192k','-metadata','title=Cyclone • Snazzikopia • Model preview',dest)
    print(dest)


if __name__=='__main__':
    render()
