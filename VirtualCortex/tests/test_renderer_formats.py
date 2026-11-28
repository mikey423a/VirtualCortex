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

# Stereo impulse and held note yield distinguishable left and right paths.
frames=19200
signals=[value for i in range(frames) for value in
         (.24 if i==100 else 0., .14*math.sin(i*.045) if i<3000 else 0.)]
payload=struct.pack(f'<{len(signals)}f',*signals)
fmt=struct.pack('<HHIIHH',3,2,rate,rate*8,8,32)
riff=b'WAVEfmt '+struct.pack('<I',len(fmt))+fmt+b'data'+struct.pack('<I',len(payload))+payload
stereo=base/'routing.wav'
stereo.write_bytes(b'RIFF'+struct.pack('<I',len(riff))+riff)

def routed_wav(name, commands):
    config=base/f'{name}.txt'
    config.write_text(commands)
    out=base/f'{name}.wav'
    result=subprocess.run([renderer,str(stereo),str(out),'--grid',str(config)],
                          capture_output=True,text=True)
    assert result.returncode==0,result.stderr
    data=out.read_bytes()
    assert data[36:40]==b'data'
    return data[44:]

effects=('lane 0 on\nlane 1 on\n'
         'slot 0 0 "Tape Echo" on\n'
         'advanced 0 0 teTime 25\nadvanced 0 0 teMix 1\n'
         'advanced 0 0 teFeedback 0\nadvanced 0 0 teSpread 0\n'
         'advanced 0 0 teWow 0\nadvanced 0 0 teFlutter 0\n'
         'slot 1 1 "Reverse Delay" on\n'
         'advanced 1 1 rdTime 50\nadvanced 1 1 rdMix 1\n'
         'advanced 1 1 rdFeedback 0\n')
parallel=routed_wav('explicit-parallel','routing parallel\n'+effects)
assert parallel==routed_wav('implicit-parallel',effects)
series=routed_wav('series','routing series\n'+effects)
assert series!=parallel
samples=struct.unpack(f'<{len(signals)}f',series)
assert sum(value*value for value in samples)>1e-5

# Route after the first Tape Echo and before Reverse Delay, bypassing two
# extra echoes by selecting a source tap and a different row entry point.
custom=('routing custom\nroute 0 output off\nroute 1 input off\n'
        'route 1 from 0 1\nroute 1 entry 1\n'+effects+
        'slot 0 1 "Tape Echo" on\nadvanced 0 1 teTime 25\nadvanced 0 1 teMix 1\n'
        'slot 1 0 "Tape Echo" on\nadvanced 1 0 teTime 25\nadvanced 1 0 teMix 1\n')
assert routed_wav('custom-tap-entry',custom)==series
assert routed_wav('custom-late-tap',custom.replace('from 0 1','from 0 8'))!=series
assert routed_wav('custom-early-entry',custom.replace('entry 1','entry 0'))!=series

# In Dual Mono the left chain echoes while the right stays dry.
dual=routed_wav('dual-mono','routing dual-mono\n'+effects.split('slot 1 1')[0]+'lane 2 on\n')
dual=struct.unpack(f'<{len(signals)}f',dual)
source=struct.unpack(f'<{len(signals)}f',payload)
assert dual[1::2]==source[1::2]
assert all(x==0. for x in dual[:2*(100+1200):2])
assert abs(dual[2*(100+1200)])>0.05

# Balance, phase and summing are active on the first frame.
trimmed=routed_wav('summed-custom','routing custom\nlane 0 on\nlane 1 on\n'
                   'route-average off\nroute 1 invert on\nroute 1 balance -0.5\n')
trimmed=struct.unpack(f'<{len(signals)}f',trimmed)
assert trimmed[::2]==(0.,)*frames
assert trimmed[1::2]==tuple(x*.5 for x in source[1::2])
print('WAV routing passed: parallel default, serial effects, custom taps and entries, dual mono and summed mixer')

# A supplied tempo takes precedence over each block's own fallback only
# when that block has sync enabled. Check two delays and a modulator in series.
tempo_chain=('routing series\nlane 2 on\n'+effects+
             'slot 2 0 "Harmonic Tremolo" on\n'
             'advanced 0 0 teBeats 0.125\nadvanced 0 0 teBpm 60\n'
             'advanced 1 1 rdBeats 0.125\nadvanced 1 1 rdBpm 200\n'
             'advanced 2 0 htBeats 0.5\nadvanced 2 0 htBpm 120\n')
sync=('advanced 0 0 teSync 1\nadvanced 1 1 rdSync 1\nadvanced 2 0 htSync 1\n')
rendered=routed_wav('shared-tempo','tempo 150\n'+tempo_chain+sync)
manual=routed_wav('manual-tempo-equivalent',tempo_chain+
                  'advanced 0 0 teTime 50\nadvanced 1 1 rdTime 50\nadvanced 2 0 htRate 5\n')
assert rendered==manual
assert sum(x*x for x in struct.unpack(f'<{len(signals)}f',rendered))>1e-5
fallback=routed_wav('fallback-tempo',tempo_chain+sync)
assert rendered!=fallback
fallback_manual=routed_wav('manual-fallback-equivalent',tempo_chain+
                           'advanced 0 0 teTime 125\nadvanced 1 1 rdTime 37.5\nadvanced 2 0 htRate 4\n')
assert fallback==fallback_manual
assert routed_wav('tempo-with-sync-off','tempo 150\n'+tempo_chain)==routed_wav('sync-off',tempo_chain)
print('WAV tempo passed: shared clock, per-slot fallbacks and sync-off timing')

# New amps are actual grid processors and their output can feed a Cabinet.
def one_slot_grid(name):
    return f'lane 0 on\nslot 0 0 "{name}" on\n'
clean_amp=routed_wav('american-clean',one_slot_grid('American Clean'))
high_amp=routed_wav('tight-high-gain',one_slot_grid('Tight High Gain'))
assert clean_amp!=high_amp and clean_amp!=payload and high_amp!=payload
clean_with_cab=routed_wav('american-clean-cab',one_slot_grid('American Clean')+'slot 0 1 Cabinet on\n')
assert clean_amp!=clean_with_cab
for rendered in (clean_amp,high_amp,clean_with_cab):
    stereo_values=struct.unpack(f'<{len(signals)}f',rendered)
    assert all(math.isfinite(value) for value in stereo_values)
    assert sum(value*value for value in stereo_values)>1e-4
print('WAV amps passed: original voices produce distinct output, cabinet consumes the amp signal')

swell_grid=one_slot_grid('Auto Swell')+'advanced 0 0 asRise 100\n'
swell=routed_wav('auto-swell',swell_grid)
assert swell!=payload and max(map(abs,struct.unpack(f'<{len(signals)}f',swell)))>.001
assert routed_wav('auto-swell-dry',swell_grid+'advanced 0 0 asMix 0\n')==payload

fuzz_grid=one_slot_grid('Octave Fuzz')
octave=routed_wav('octave-fuzz',fuzz_grid+'advanced 0 0 ofOctave 1\n')
plain_fuzz=routed_wav('fuzz',fuzz_grid+'advanced 0 0 ofOctave 0\n')
assert octave!=plain_fuzz and octave!=payload and plain_fuzz!=payload
print('WAV effects passed: Auto Swell dry mix and Octave Fuzz blend respond in named grid slots')

adt_grid=one_slot_grid('Stereo ADT')+'advanced 0 0 adtDelay 12\nadvanced 0 0 adtDrift 0\n'
adt=routed_wav('stereo-adt',adt_grid+'advanced 0 0 adtMix 1\n')
adt_left=struct.unpack(f'<{len(signals)}f',adt)[::2]
first_wet=next(i for i,sample in enumerate(adt_left) if abs(sample)>1e-5)
assert first_wet==100+576
assert routed_wav('stereo-adt-dry',adt_grid+'advanced 0 0 adtMix 0\n')==payload

tamer_grid=one_slot_grid('High Band Tamer')+'advanced 0 0 hbtThreshold -54\n'
assert routed_wav('high-band-tamer',tamer_grid+'advanced 0 0 hbtMaxCut 18\n')!=payload
assert routed_wav('high-band-tamer-dry',tamer_grid+'advanced 0 0 hbtMaxCut 0\n')==payload
print('WAV effects passed: ADT starts at the requested delay and Tamer amount controls high-band cut')

glitch_grid=(one_slot_grid('Glitch Repeat')+
             'advanced 0 0 grBeats 0.25\nadvanced 0 0 grBursts 4\nadvanced 0 0 grMix 1\n')
glitch=routed_wav('glitch-synced','tempo 150\n'+glitch_grid+'advanced 0 0 grSync 1\n')
assert glitch==routed_wav('glitch-manual',glitch_grid+'advanced 0 0 grSync 0\nadvanced 0 0 grStep 100\n')
assert glitch!=payload and glitch!=routed_wav('glitch-reverse','tempo 150\n'+glitch_grid+'advanced 0 0 grReverse 1\n')
overtone_grid=one_slot_grid('Feedback Overtone')+'advanced 0 0 foRise 20\n'
with_overtone=routed_wav('feedback-overtone',overtone_grid+'advanced 0 0 foAmount 1\n')
overtone_right=struct.unpack(f'<{len(signals)}f',with_overtone)[1::2]
assert max(map(abs,overtone_right[3200:5100]))>.002
assert routed_wav('feedback-dry',overtone_grid+'advanced 0 0 foAmount 0\n')==payload
print('WAV effects passed: Glitch clock and reverse binding, overtone release and dry mode')

strings_grid=one_slot_grid('Sympathetic Strings')
assert routed_wav('strings-dry',strings_grid+'advanced 0 0 ssMix 0\n')==payload
minor=routed_wav('strings-minor',strings_grid+'advanced 0 0 ssMinor 1\n')
major=routed_wav('strings-major',strings_grid+'advanced 0 0 ssMinor 0\n')
assert minor!=major and minor!=payload and major!=payload
print('WAV effects passed: Sympathetic Strings grid placement, tuning and exact dry mix')

spectral=one_slot_grid('Spectral Glitch')+'advanced 0 0 sgCentre 450\n'
wet=routed_wav('spectral-sync','tempo 150\n'+spectral)
assert wet!=payload
assert wet==routed_wav('spectral-manual',spectral+'advanced 0 0 sgSync 0\nadvanced 0 0 sgStep 100\n')
assert wet!=routed_wav('spectral-reverse','tempo 150\n'+spectral+'advanced 0 0 sgReverse 1\n')
assert payload==routed_wav('spectral-dry',spectral+'advanced 0 0 sgMix 0\n')

chord=one_slot_grid('Chordal Resonator')
renders=[routed_wav('chord-'+str(mode),chord+f'advanced 0 0 crMaterial {mode}\n') for mode in range(3)]
assert len(set(renders))==3 and payload not in renders
assert routed_wav('chord-dry',chord+'advanced 0 0 crMix 0\n')==payload
for index in range(1,7):
    assert routed_wav('chord-tuning-'+str(index),chord+f'advanced 0 0 crNote{index} 75\n')!=renders[0]
for control,value in [('crPick',0),('crStrike',.08),('crDamp',1),('crDecay',.18)]:
    assert routed_wav(control,chord+f'advanced 0 0 {control} {value}\n')!=renders[0]
print('Chordal Resonator passed: materials, six voice tunings, excitation, strike, damping, decay and dry mix')

transposed=routed_wav('chord-transposed',chord+'advanced 0 0 crTranspose 12\n')
notes=[40,47,50,54,59,64]
raised=chord+''.join(f'advanced 0 0 crNote{i} {n+12}\n' for i,n in enumerate(notes,1))
assert transposed==routed_wav('chord-manual-octave',raised)
assert transposed!=renders[0]
assert routed_wav('chord-midi-idle',chord+'advanced 0 0 crMidi 1\n')==renders[0]
