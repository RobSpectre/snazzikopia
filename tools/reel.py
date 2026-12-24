"""Make an offline proof of the city models and cast. No editor or network access.
Use --opening with a -SnazMovie capture for the walk, handoff and ticket.
Without a capture, render the offline tour and end on a still.
Requires Node, ffmpeg and c++.
"""
from pathlib import Path
import argparse
import os
import shutil
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Previews'
WORK = ROOT / 'Dist'


def run(*args, **kwargs):
    return sp.run(args, cwd=ROOT, check=True, **kwargs)


def render(scratch, frames=range(249)):
    frames=[i for i in frames if not (scratch/f'{i:03d}.png').exists()]
    if not frames:
        return
    binary, scene = scratch / 'preview', scratch / 'frame.scene'
    run(os.getenv('CXX', 'c++'), '-std=c++17', '-pthread', '-O3', 'tools/preview.cpp', '-o', binary)
    for i in frames:
        path = scratch / f'{i:03d}.png'
        run('node', 'tools/reel.mjs', str(i), scene, '1024', os.environ.get('SNAZ_SAMPLES','5'))
        frame = run(binary, scene, stdout=sp.PIPE).stdout
        assert len(frame) == 1024*576*3
        run('ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-video_size', '1024x576',
            '-i', '-', '-frames:v', '1', scratch/'next.png', input=frame)
        (scratch/'next.png').replace(path)
        if i%10 == 0:
            print(f'{i+1}/249', flush=True)


def assemble(cache, scratch, opening):
    """Cut into a temporary sequence so the cached offline shots stay reusable."""
    for first, end in ((58,157), (285,336)):
        for i in range(first,end):
            path=opening/f'frame-{i:05}.png'
            if not path.is_file():
                raise FileNotFoundError(path)

    def insert(source, offset, count, filters=''):
        run('ffmpeg','-nostdin','-v','error','-xerror','-cpucount','2','-filter_threads','1',
            '-threads','1',*source,'-frames:v',str(count),
            '-vf',filters+'scale=1024:576:flags=lanczos,format=rgb24',
            '-start_number',str(offset),'-compression_level','1','-threads','1',scratch/'%03d.png')
        if not all((scratch/f'{i:03}.png').is_file() for i in range(offset,offset+count)):
            raise ValueError(f'Incomplete insert at frame {offset}')

    # Fleur walks in before the city tour, then returns to deliver the note.
    for first, offset, count in ((58,0,39),(97,189,60)):
        insert(['-framerate','15','-start_number',str(first),'-i',opening/'frame-%05d.png'],offset,count)
    ada=WORK/'ada-lovedog'
    if all((ada/f'{i:03}.png').is_file() for i in range(50,80)):
        insert(['-framerate','15','-start_number','50','-i',ada/'%03d.png'],159,30)
    else:
        # The source archive includes the same 15 fps study without its PNG cache.
        insert(['-i',ROOT/'Previews'/'Ada.mp4'],159,30,'trim=start_frame=50:end_frame=80,setpts=PTS-STARTPTS,')
    render(cache,range(39,159))
    for i in range(39,159):
        name=f'{i:03}.png'
        if cache!=scratch:
            shutil.copyfile(cache/name,scratch/name)


def mix(scratch, title, opening=None):
    # Start at the settled camera, just before the invitation pops up.
    if opening is not None:
        if not all((opening/f'frame-{i:05}.png').is_file() for i in range(285,336)):
            raise ValueError('The opening needs Unreal frames 285 through 335')
        card = ['-framerate','15','-start_number','285','-t','3.4','-i',opening/'frame-%05d.png']
    else:
        card = ['-loop','1','-framerate','15','-t','3.4','-i',title]
    # Fade down the new Suno performance for Rob's existing spoken recollection.
    filters = (
        '[0:v]setsar=1,format=yuv420p,fade=in:d=0.36[scene];'
        '[1:v]scale=1024:576,setsar=1,format=yuv420p[ticket];'
        '[scene][ticket]concat=n=2:v=1:a=0,fade=out:st=19.45:d=0.55[show];'
        "[2:a]volume='0.19+0.49*min(1,max(0,max((5.4-t)/1.1,(t-16)/1.25)))':eval=frame,"
        'afade=t=in:d=0.4,afade=t=out:st=18.55:d=1.45[bed];'
        '[3:a]adelay=5240:all=1,volume=1.18[voice];'
        '[bed][voice]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.92:level=0[mix]'
    )
    run('ffmpeg','-v','error','-y','-cpucount','2','-filter_complex_threads','1',
        '-framerate','15','-i',scratch/'%03d.png',*card,
        '-t','20','-i','Content/Audio/music_city.wav','-i','Content/Voice/shed.wav',
        '-filter_complex',filters,'-map','[show]','-map','[mix]',
        '-t','20','-c:v','libx264','-pix_fmt','yuv420p','-crf','16','-preset','medium',
        '-movflags','+faststart','-c:a','aac','-b:a','192k','-metadata','title=Snazzikopia • For Jessica',
        OUT/'For-Jessica.mp4')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--frames',type=Path,help='retain a directory of intermediate frames')
    ending=parser.add_mutually_exclusive_group()
    ending.add_argument('--title',type=Path,default=OUT/'title.png')
    ending.add_argument('--opening',type=Path,help='Unreal -SnazMovie directory for the walk, handoff and ticket')
    args=parser.parse_args()
    WORK.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=WORK) as tmp:
        folder=(args.frames or Path(tmp)).resolve()
        folder.mkdir(exist_ok=True,parents=True)
        if args.opening:
            assembly=Path(tmp).resolve()
            assemble(folder,assembly,args.opening.resolve())
            mix(assembly,args.title.resolve(),args.opening.resolve())
        else:
            render(folder)
            mix(folder,args.title.resolve())
