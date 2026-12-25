"""Driver and commandlet contract tests with isolated fixtures, no Unreal dependency."""
import json
import os
from pathlib import Path
import subprocess
import sys
import runpy
import struct
import unittest
from unittest.mock import patch, Mock
import tempfile

REPO=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(REPO/"tools"))
import native


class BuildTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(prefix="snaz native ")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name).resolve()
        self.content=self.root/"Content"
        self.saved=self.root/"Saved"
        self.engine=self.root/"UE_5.5"/"Engine"
        for d in ["Content/Data","Content/Voice","Content/Audio","UE_5.5/Engine","Saved","tools"]:
            (self.root/d).mkdir(parents=True)
        self.project=self.root/"Snazzikopia.uproject"
        self.bootstrap=self.root/"tools/prepare.py"
        self.project.touch()
        self.bootstrap.touch()
        self.city=self.content/"Data/City.json"
        self.audio=["voice_jim","music_main","jump"]
        self.city.write_text(json.dumps({"schema":1,"audio":self.audio}))
        for path in ["Voice/jim","Audio/music_main","Audio/jump"]:
            (self.content/(path+".wav")).touch()
        self.receipt=self.saved/"SnazPrepared.json"
        system=patch.object(native.platform,"system",return_value="Linux")
        system.start()
        self.addCleanup(system.stop)
        # Keep inherited credentials out of mocked command arguments and failure logs.
        environment=patch.object(native,"os",environ={})
        environment.start()
        self.addCleanup(environment.stop)
        for name,value in {"ROOT":self.root,"PROJECT":self.project,"BOOTSTRAP":self.bootstrap,
                           "RECEIPT":self.receipt}.items():
            p=patch.object(native,name,value)
            p.start()
            self.addCleanup(p.stop)

    def prepare(self,*args,**kw):
        if "-run=pythonscript" in args:
            self.receipt.write_text(json.dumps({"token":kw["env"]["SNAZ_PREPARE_TOKEN"],
                                                "waves":sorted(self.audio)}))

    def tools(self,system):
        host,build,uat,command,editor=native.host_tools(system,self.engine)
        for path in {build,uat,command,editor}:
            path.parent.mkdir(exist_ok=True,parents=True)
            path.touch()
        return host

    def test_all(self):
        def recorder(*args,**kw):
            if "-SnazSmoke" in args:
                (self.saved/"SnazSmoke.ok").write_text("passed")
            self.prepare(*args,**kw)
        for system,expected in [("Darwin","Mac"),("Linux","Linux"),("Windows","Win64")]:
            self.assertEqual(self.tools(system),expected)
            for cmd in ("play","demo","movie","house","house-movie","prepare","smoke","package"):
                with patch.object(native.platform,"system",return_value=system), patch.object(native,"run",side_effect=recorder) as record:
                    native.build_game(cmd,self.engine.parent)
                log=record.call_args_list
                self.assertEqual(len(log),2 if cmd=="prepare" else 3)
                self.assertEqual(log[0].args[1:4],("SnazzikopiaEditor",expected,"Development"))
                self.assertIn(f"-script={self.bootstrap.as_posix()}",log[1].args)
                self.assertIn("-AllowCommandletAudio",log[1].args)
                if cmd=="smoke":
                    for arg in ["-SnazSmoke","-unattended","-nosound","-game"]:
                        self.assertIn(arg,log[2].args)
                    self.assertNotIn("-nullrhi",log[2].args)
                if cmd=="play":self.assertIn("-game",log[2].args)
                self.assertEqual("-SnazHouse" in log[-1].args,cmd in ("house","house-movie"))
                if cmd in ("demo","house"):
                    for arg in ["-game","-SnazCapture","-windowed","-ResX=1600","-ResY=900"]:
                        self.assertIn(arg,log[2].args)
                    self.assertNotIn("-nosound",log[2].args)
                    self.assertNotIn("-SnazSmoke",log[2].args)
                elif cmd in ("movie","house-movie"):
                    for arg in ["-game","-SnazMovie","-SnazCapture","-nosound","-ResX=1280","-ResY=720"]:
                        self.assertIn(arg,log[2].args)
                else:self.assertNotIn("-SnazCapture",log[-1].args)
                if cmd=="package":
                    self.assertIn(f"-platform={expected}",log[2].args)
                    self.assertIn(f"-archivedirectory={self.root / 'Dist'}",log[2].args)

    def test_compact_package(self):
        self.tools("Linux")
        native.os.cpu_count.return_value=12
        with patch.object(native,"run",side_effect=self.prepare) as record:
            native.build_game("package",self.engine.parent,compact=True)
        build,prepare,package=record.call_args_list
        self.assertIn("-ubtargs=-MaxParallelActions=1",package.args)
        self.assertIn("-AdditionalCookerOptions="+next(a for a in prepare.args
                      if str(a).startswith("-ini:Engine:")),package.args)
        self.assertEqual(package.kwargs["env"]["TMPDIR"],str(self.root/"Dist/native-tmp"))
        self.assertNotIn("SNAZ_PREPARE_TOKEN",package.kwargs["env"])

    def test_streets_and_handheld(self):
        for host in ["Darwin","Windows","Linux"]:
            self.tools(host)
            for mode in ["play", "streets", "streets-movie"]:
                with self.subTest(host=host,mode=mode), patch.object(native.platform,"system",return_value=host), patch.object(native,"run",side_effect=self.prepare) as calls:
                    native.build_game(mode,self.engine.parent,handheld=True)
                    launch=calls.call_args_list[-1].args
                    self.assertIn("-SnazHandheld",launch)
                    if mode=="play":
                        self.assertIn("-ResX=1280",launch)
                        self.assertIn("-ResY=720",launch)
                    self.assertEqual("-SnazStreets" in launch,mode!="play")
                    self.assertEqual("-SnazCapture" in launch,mode!="play")
                    self.assertEqual("-SnazMovie" in launch,mode=="streets-movie")

    def test_compact_demo(self):
        self.tools("Linux")
        native.os.cpu_count.return_value=12
        with patch.object(native,"run",side_effect=self.prepare) as record:
            native.build_game("demo",self.engine.parent,compact=True)
        build,prepare,game=record.call_args_list
        self.assertIn("-MaxParallelActions=1",build.args)
        self.assertIn("-ResX=960",game.args)
        self.assertIn("-ResY=540",game.args)
        self.assertIn("-SnazCapture",game.args)
        for step in (build,prepare,game):
            self.assertEqual(step.kwargs["env"]["TMPDIR"],str(self.root/"Dist/native-tmp"))
        for step in (prepare,game):
            self.assertTrue(any("NumUnusedShaderCompilingThreads=11," in str(arg) for arg in step.args))
        self.assertNotIn("SNAZ_PREPARE_TOKEN",game.kwargs["env"])
        self.assertEqual(native.os.environ,{})

    def test_preflight(self):
        with self.assertRaisesRegex(RuntimeError,"Set UE_ROOT"):
            native.build_game("play",self.engine.parent)
        self.tools("Linux")
        self.city.unlink()
        with self.assertRaisesRegex(RuntimeError,"Missing Content/Data"):
            native.build_game("play",self.engine.parent)

    def test_incomplete_project_stops_before_compiling(self):
        self.tools("Darwin")
        with patch.object(native.platform,"system",return_value="Darwin"), patch.object(native,"run") as run:
            for path in [self.project,self.bootstrap,self.content/"Voice/jim.wav",self.content/"Audio/jump.wav"]:
                with self.subTest(path=path):
                    path.unlink()
                    with self.assertRaisesRegex(RuntimeError,path.stem):
                        native.build_game("play",self.engine.parent)
                    path.touch()
            extra=self.content/"Audio/voice_jim.wav"
            extra.touch()
            with self.assertRaisesRegex(RuntimeError,"duplicate WAV"):
                native.build_game("play",self.engine.parent)
            extra.unlink()
            for data in ["{", "null", '{"schema":1,"audio":[null]}', '{"schema":1,"audio":["jump","jump"]}']:
                with self.subTest(city=data):
                    self.city.write_text(data)
                    with self.assertRaisesRegex(RuntimeError,"City.json"):
                        native.build_game("play",self.engine.parent)
            self.assertEqual(run.call_count,0)

    def test_sculpted_cast_must_match_the_city(self):
        cast=self.content/"Data/Cast.bin"
        self.city.write_text(json.dumps({"schema":1,"audio":self.audio,
            "rigs":[{"joints":[{"id":"head","mesh":"fleur/head"},{"id":"tail","parts":[1]}]}]}))
        with self.assertRaisesRegex(RuntimeError,"Missing Content/Data/Cast.bin"):
            native.check_project()
        def write(name,blob):
            header=json.dumps({"meshes":[{"id":name,"lods":[{"v":1,"i":3,"vo":0,"io":28}]}]}).encode()
            cast.write_bytes(struct.pack("<4sII",b"SNZC",1,len(header))+header+bytes(blob))
        write("fleur/head",40)
        self.assertEqual(native.check_project(),["jump","music_main","voice_jim"])
        write("fleur/head",39)
        with self.assertRaisesRegex(RuntimeError,"cut short"):
            native.check_project()
        write("molly/head",40)
        with self.assertRaisesRegex(RuntimeError,"different bakes. Missing fleur/head"):
            native.check_project()
        cast.write_bytes(b"not a cast")
        with self.assertRaisesRegex(RuntimeError,"Cannot read Content/Data/Cast.bin"):
            native.check_project()

    def test_mixed_case_asset_matches_lowercase_receipt(self):
        self.audio.append("voice_Ada")
        self.city.write_text(json.dumps({"schema":1,"audio":self.audio}))
        (self.content/"Voice/Ada.wav").touch()
        self.assertEqual(native.check_project(),["jump","music_main","voice_ada","voice_jim"])

    def test_invalid_or_incomplete_receipts_prevent_packaging(self):
        self.tools("Linux")
        for data in ["{","null","[]",'{"token":"TOKEN","waves":["jump"]}']:
            def prepare(*args,**kw):
                if "-run=pythonscript" in args:
                    self.receipt.write_text(data.replace("TOKEN",kw["env"]["SNAZ_PREPARE_TOKEN"]))
            with self.subTest(data=data), patch.object(native,"run",side_effect=prepare) as run:
                with self.assertRaisesRegex(RuntimeError,"Snazzikopia.log"):
                    native.build_game("package",self.engine.parent)
                self.assertEqual(run.call_count,2)

    def test_old_receipt(self):
        self.tools("Linux")
        self.receipt.write_text(json.dumps({"token":"old","waves":sorted(self.audio)}))
        with patch.object(native,"run") as recorder:
            with self.assertRaisesRegex(RuntimeError,"did not finish"):
                native.build_game("play",self.engine.parent)
            self.assertEqual(recorder.call_count,2)

    def test_nonzero_return(self):
        self.tools("Linux")
        with patch.object(native,"run",side_effect=subprocess.CalledProcessError(1,"Build.sh")) as recorder:
            with self.assertRaises(subprocess.CalledProcessError):
                native.build_game("package",self.engine.parent)
            self.assertEqual(recorder.call_count,1)

    def test_stale_smoke_result(self):
        self.tools("Linux")
        (self.saved/"SnazSmoke.ok").write_text("passed")
        with patch.object(native,"run",side_effect=self.prepare):
            with self.assertRaisesRegex(RuntimeError,"closed before"):
                native.build_game("smoke",self.engine.parent)

    def test_unreal_contract(self):
        objs={}
        class Asset:
            def set_editor_property(self,key,value):setattr(self,key,value)
            def get_editor_property(self,key):return getattr(self,key)
            def get_path_name(self):return self.path
        class SoundWave(Asset):pass
        class Texture2D(Asset):pass
        class Task(Asset):
            def get_objects(self):return self.results
        def imported(tasks):
            for task in tasks:
                path=f"{task.destination_path}/{task.destination_name}"
                if task.destination_name=="T_SnazNoise":
                    # An uncompressed TGA carries its size and every pixel.
                    data=Path(task.filename).read_bytes()
                    width,height=struct.unpack_from("<HH",data,12)
                    self.assertEqual(len(data),18+width*height*3)
                    obj=Texture2D()
                else:obj=SoundWave()
                obj.path=path+"."+task.destination_name
                objs[path]=obj
                task.results=[obj]
        def console(world,command):
            # Snaz.WireOffset in SnazLook.cpp does this inside the editor module.
            name,path=command.split()
            self.assertEqual(name,"Snaz.WireOffset")
            objs[path].always_evaluate_world_position_offset=True
        def create(name,folder,*args):
            obj=Asset();objs[folder+"/"+name]=obj;return obj
        f=Mock()
        f.Paths.convert_relative_path_to_full.side_effect=lambda path:str(path)
        f.Paths.project_content_dir.return_value=self.content
        f.Paths.project_saved_dir.return_value=self.saved
        f.Material=Asset
        f.AssetImportTask=Task
        f.SoundWave=SoundWave
        f.Texture2D=Texture2D
        f.SystemLibrary.execute_console_command.side_effect=console
        f.SoundFactory=Asset
        f.get_editor_subsystem.return_value.does_asset_exist.side_effect=lambda path:path in objs
        f.get_editor_subsystem.return_value.load_asset.side_effect=lambda path:objs[path]
        f.AssetToolsHelpers.get_asset_tools.return_value.import_asset_tasks.side_effect=imported
        f.AssetToolsHelpers.get_asset_tools.return_value.create_asset.side_effect=create
        m=f.MaterialEditingLibrary
        m.create_material_expression.side_effect=lambda *args:Asset()
        with patch.dict(sys.modules,{"unreal":f}), patch.dict(os.environ,{"SNAZ_PREPARE_TOKEN":"ok"}):
            runpy.run_path(str(REPO/"tools/prepare.py"))
            self.assertTrue(objs["/Game/Generated/music_main"].looping)
            self.assertEqual(objs["/Game/Generated/music_main"].loading_behavior,f.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
            self.assertFalse(objs["/Game/Generated/jump"].looping)
            self.assertFalse(objs["/Game/Generated/voice_jim"].looping)
            for name in ("M_Snaz","M_SnazSnow","M_SnazPuff","T_SnazNoise"):self.assertIn("/Game/Generated/"+name,objs)
            self.assertTrue(objs["/Game/Generated/M_Snaz"].used_with_instanced_static_meshes)
            self.assertTrue(objs["/Game/Generated/T_SnazNoise"].never_stream)
            self.assertEqual(json.loads(self.receipt.read_text()),{"token":"ok","waves":sorted(self.audio)})
            # Eight toy inputs, nine set per piece or actor, one interpolator, three for the snowfall and eight for the steam.
            self.assertEqual(m.connect_material_expressions.call_count,29)
            self.assertEqual(m.connect_material_property.call_count,8)
            runpy.run_path(str(REPO/"tools/prepare.py"))
            self.assertEqual(m.delete_all_material_expressions.call_count,3)
            self.receipt.unlink()
            with patch.dict(os.environ,{"SNAZ_ONLY_MATERIAL":"1"}):
                runpy.run_path(str(REPO/"tools/prepare.py"))
            self.assertFalse(self.receipt.exists())
            with patch.object(f.SystemLibrary,"execute_console_command"):
                with self.assertRaisesRegex(RuntimeError,"Rebuild the editor module"):
                    runpy.run_path(str(REPO/"tools/prepare.py"))
            m.connect_material_property.return_value=False
            with self.assertRaisesRegex(RuntimeError,"wire material"):
                runpy.run_path(str(REPO/"tools/prepare.py"))
            extra=self.content/"Audio/extra.wav"
            extra.touch()
            with self.assertRaisesRegex(RuntimeError,"match the WAV list"):
                runpy.run_path(str(REPO/"tools/prepare.py"))
            extra.unlink()
            stale=self.content/"Generated/other.uasset"
            stale.parent.mkdir(exist_ok=True)
            stale.touch()
            with self.assertRaisesRegex(RuntimeError,"extra asset"):
                runpy.run_path(str(REPO/"tools/prepare.py"))
            stale.unlink()
            (self.content/"Audio/jump.wav").unlink()
            with self.assertRaisesRegex(RuntimeError,"WAV source"):
                runpy.run_path(str(REPO/"tools/prepare.py"))

if __name__=="__main__":unittest.main()
