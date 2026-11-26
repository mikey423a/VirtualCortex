import struct,math,subprocess,pathlib,sys,tempfile
temp=tempfile.TemporaryDirectory(prefix='vc-wav-test-')
base=pathlib.Path(temp.name)
renderer=sys.argv[1]
for kind in ['float','extfloat','pcm24']:
    data=b''.join(struct.pack('<f',.2*math.sin(i*.03)) for i in range(1024)) if kind!='pcm24' else b''.join(int(.2*8388607*math.sin(i*.03)).to_bytes(3,'little',signed=True) for i in range(1024))
    tag=3 if kind!='pcm24' else 1;bits=32 if tag==3 else 24
    fmt=struct.pack('<HHIIHH',tag if kind!='extfloat' else 0xfffe,1,48000,48000*(bits//8),bits//8,bits)
    if kind=='extfloat':fmt+=struct.pack('<HHI',22,bits,0)+struct.pack('<I',3)+bytes.fromhex('00001000800000aa00389b71')
    riff=b'WAVEfmt '+struct.pack('<I',len(fmt))+fmt+b'data'+struct.pack('<I',len(data))+data
    inp=base/(kind+'.wav');out=base/(kind+'-out.wav');inp.write_bytes(b'RIFF'+struct.pack('<I',len(riff))+riff)
    result=subprocess.run([renderer,str(inp),str(out)],capture_output=True,text=True)
    assert result.returncode==0,(kind,result.stderr)
    b=out.read_bytes();assert b[:4]==b'RIFF' and struct.unpack_from('<H',b,20)[0]==tag and struct.unpack_from('<H',b,34)[0]==bits
    print(kind,result.stdout.strip(),len(b))

# Render real advanced grid slots through the WAV entry point. A minimal pitch
# change keeps the wet path active without materially changing these tones.
rate=48000
later,earlier=2048,1280
tones=[.08*sum(math.sin(2*math.pi*note*i/(2*later)) for note in (31,127,211))
       for i in range(15000)]
payload=struct.pack(f'<{len(tones)}f',*tones)
fmt=struct.pack('<HHIIHH',3,1,rate,rate*4,4,32)
riff=b'WAVEfmt '+struct.pack('<I',len(fmt))+fmt+b'data'+struct.pack('<I',len(payload))+payload
inp=base/'pitch-grid.wav'
inp.write_bytes(b'RIFF'+struct.pack('<I',len(riff))+riff)

for setting,delay in ((0,later),(1,earlier)):
    cfg=base/f'pitch-{setting}.txt'
    cfg.write_text('lane 0 on\nslot 0 0 "Polyphonic Pitch Shift" on\n'
                   'advanced 0 0 ppTranspose 0.0001\n'
                   f'advanced 0 0 ppShortDelay {setting}\n')
    out=base/f'pitch-{setting}.wav'
    result=subprocess.run([renderer,str(inp),str(out),'--grid',str(cfg)],capture_output=True,text=True)
    assert result.returncode==0,result.stderr
    data=out.read_bytes()
    assert data[36:40]==b'data'
    rendered=struct.unpack_from(f'<{len(tones)}f',data,44)
    start=3*later
    energy=sum(v*v for v in tones[start:])
    error=sum((rendered[i]-tones[i-delay])**2 for i in range(start,len(tones)))
    other=earlier if setting==0 else later
    wrong_delay=sum((rendered[i]-tones[i-other])**2 for i in range(start,len(tones)))
    assert error<energy*.005 and error<wrong_delay*.05,(setting,error,wrong_delay)
    print(f'Pitch render setting {setting}: {delay} samples of wet latency, normalized error {error/energy:.6f}')
