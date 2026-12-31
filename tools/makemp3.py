"""Packs a rendered sound file for listening: makemp3.py in.wav out.mp3"""
import subprocess, sys, shutil
subprocess.run([shutil.which('ffmpeg') or 'ffmpeg.cmd', '-v', 'error', '-y', '-i', sys.argv[1], '-af', 'afade=t=out:st=160:d=8', '-b:a', '256k', sys.argv[2]], check=True)
