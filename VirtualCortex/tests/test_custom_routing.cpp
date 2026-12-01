#include "DSP/ParallelGrid.h"
#include <iostream>
#include <stdexcept>
#include <limits>
static void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
static bool near(float a,float b){return std::abs(a-b)<1e-5f;}
int main(){try{
 {
  vc::RowRouting routes;
  check(routes.canUseForParallelInsert(2),"Default route should be available");
  check(!routes.canUseForParallelInsert(4),"Out-of-range route available for insertion");
  routes.rows[2].sourceTaps[0]=3;
  check(vc::RowRouting::valid(routes)&&!routes.canUseForParallelInsert(2),
        "Saved tap on a disconnected source should reserve the row");
  routes.rows[2]=vc::RowRoute{};
  routes.rows[3].sources=8;
  check(!routes.canUseForParallelInsert(2),"Row feeding a downstream tap should be reserved");
  check(routes.canUseForParallelInsert(1),"Unrelated row was reserved");
 }
 vc::SignalGrid grid;for(int r=0;r<4;++r)grid.set(r,7-r,{vc::BlockType::Gain,true});
 vc::ParallelGrid engine;check(engine.configure(grid,{true,true,true,true}),"configure");vc::RowRouting config;
 auto pass=[](std::size_t,std::size_t,vc::BlockType,std::array<float,2>x){return x;};
 engine.setRowRouting(config);engine.prepareMixer(48000);
 auto run=[&](std::array<float,2>x){return engine.processStereoFrame(x,vc::ParallelGrid::Mode::Custom,pass);};
 check(run({.2f,.4f})==std::array<float,2>{.2f,.4f},"Parallel average changes dry unity");
 config.rows[0].output=config.rows[1].output=config.rows[2].output=false;config.rows[1].sources=config.rows[2].sources=2;config.rows[3].sources=12;engine.setRowRouting(config);
 int calls=0;auto y=engine.processStereoFrame({.1f,.2f},vc::ParallelGrid::Mode::Custom,[&](std::size_t r,std::size_t c,vc::BlockType,std::array<float,2>x){++calls;check(c==7-r,"Physical slot mismatch");for(auto& v:x)v*=float(r+1);return x;});
 check(calls==4&&near(y[0],1)&&near(y[1],2),"Split merge must process upstream once and average branches");
 config.average=false;engine.setRowRouting(config);check(near(run({.2f,.4f})[0],.4f),"Sum mode merge wrong");
 auto bad=config;bad.rows[0].sources=2;check(!engine.setRowRouting(bad),"Self feedback accepted");bad=config;bad.rows[1].sources=8;check(!engine.setRowRouting(bad),"Backward connection accepted");bad=config;bad.rows[3].gainDb=std::numeric_limits<float>::quiet_NaN();check(!engine.setRowRouting(bad),"NaN gain accepted");
 // Two independent stereo-represented mono chains: no crossfeed or 6 dB loss.
 config={};config.average=false;config.rows[0].channel=1;config.rows[0].output=false;config.rows[1].sources=2;config.rows[1].balance=-1;config.rows[2].channel=2;config.rows[2].output=false;config.rows[3].sources=8;config.rows[3].balance=1;engine.setRowRouting(config);engine.prepareMixer(48000);
 check(run({.2f,.4f})==std::array<float,2>{.2f,.4f},"Independent channels wrong");check(run({.2f,0})[1]==0,"Crossfeed between independent paths");
 // Polarity transitions pass smoothly through zero, never jump sign.
 config.rows[1].invert=true;engine.setRowRouting(config);float previous=.2f;
 for(int i=0;i<12000;++i){auto f=run({.2f,0});check(std::abs(f[0]-previous)<.001f,"Gain zipper/discontinuity");previous=f[0];}check(near(previous,-.2f),"Polarity target not reached");
 config.rows[1].output=config.rows[3].output=false;engine.setRowRouting(config);check(run({.2f,.4f})==std::array<float,2>{0,0},"No output must be silent");
 config={};engine.setRowRouting(config);engine.prepareMixer(48000);engine.configure(grid,{false,false,false,false});check(run({.2f,.4f})==std::array<float,2>{0,0},"Disabled graph should mute");
 // Independent signal oracle: branch before a late multiplier, skip destination prefix,
 // merge taps from different columns, preserve holes and invoke each active slot once.
 vc::SignalGrid tapped;for(int r=0;r<4;++r)for(int c=0;c<8;++c)tapped.set(r,c,{vc::BlockType::Gain,true});
 engine.configure(tapped,{true,true,true,true});config={};config.average=false;
 config.rows[0].output=config.rows[1].output=config.rows[2].output=false;
 config.rows[1].sources=2;config.rows[1].sourceTaps[0]=3;config.rows[1].entryColumn=4;
 config.rows[2].sources=2;config.rows[2].sourceTaps[0]=0;config.rows[2].entryColumn=7;
 config.rows[3].sources=12;config.rows[3].sourceTaps[1]=6;config.rows[3].sourceTaps[2]=8;config.rows[3].entryColumn=7;
 engine.setRowRouting(config);engine.prepareMixer(48000);std::array<int,4> visited{};
 auto branch=engine.processStereoFrame({.001f,.002f},vc::ParallelGrid::Mode::Custom,[&](std::size_t r,std::size_t,vc::BlockType,std::array<float,2>x){++visited[r];for(auto& v:x)v*=2;return x;});
 // R1 tap C = input*8; R2 tap F = input*32; R3 H = input*2; R4 H doubles their sum.
 check(near(branch[0],.068f)&&near(branch[1],.136f),"Column taps/entry signal oracle failed");
 check(visited==std::array<int,4>{8,4,1,1},"Slots skipped or processed more than once");
 bad=config;bad.rows[1].sourceTaps[0]=9;check(!engine.setRowRouting(bad),"Out of range tap accepted");bad=config;bad.rows[1].entryColumn=-1;check(!engine.setRowRouting(bad),"Invalid entry accepted");
 // An empty/bypassed slot preserves the signal at its boundary.
 tapped.set(0,1,{vc::BlockType::Gain,false});tapped.set(0,2,{vc::BlockType::Empty,true});engine.configure(tapped,{true,true,false,false});
 config={};for(auto& r:config.rows)r.output=false;config.rows[1].output=true;config.rows[1].sources=2;config.rows[1].sourceTaps[0]=3;config.rows[1].entryColumn=7;
 engine.setRowRouting(config);engine.prepareMixer(48000);auto holes=engine.processStereoFrame({.1f,.2f},vc::ParallelGrid::Mode::Custom,[](std::size_t,std::size_t,vc::BlockType,std::array<float,2>x){for(auto& v:x)v*=2;return x;});
 check(near(holes[0],.4f)&&near(holes[1],.8f),"Empty/bypassed tap boundary wrong");

 // Stateful one-sample delay oracle: disconnecting a source must clock tails;
 // skipping a slot must freeze its state under the current preset semantics.
 {
  vc::SignalGrid tailGrid;tailGrid.set(0,0,{vc::BlockType::Delay,true});
  vc::ParallelGrid tailEngine;check(tailEngine.configure(tailGrid,{true,false,false,false}),"Tail configure");
  vc::RowRouting routes;check(tailEngine.setRowRouting(routes),"Tail routing");tailEngine.prepareMixer(48000);
  std::array<float,2> memory{};int visits=0;
  auto delay=[&](std::size_t r,std::size_t c,vc::BlockType,std::array<float,2> in){
   check(r==0&&c==0,"Tail moved physical slot");++visits;auto out=memory;memory=in;return out;
  };
  auto tick=[&](std::array<float,2> in){return tailEngine.processStereoFrame(in,vc::ParallelGrid::Mode::Custom,delay);};
  check(tick({.25f,-.5f})==std::array<float,2>{0,0},"Delay initial state");
  routes.rows[0].sources=0;check(tailEngine.setRowRouting(routes),"Disconnect source");
  check(tick({1,1})==std::array<float,2>{.25f,-.5f},"Disconnected source truncated tail");
  check(tick({1,1})==std::array<float,2>{0,0},"Disconnected source leaked input");
  routes.rows[0].sources=1;tailEngine.setRowRouting(routes);tick({.125f,-.25f});
  const int beforeSkip=visits;routes.rows[0].entryColumn=1;tailEngine.setRowRouting(routes);
  check(tick({.75f,.5f})==std::array<float,2>{.75f,.5f}&&visits==beforeSkip,"Skipped slot advanced state");
  routes.rows[0].entryColumn=0;tailEngine.setRowRouting(routes);
  check(tick({0,0})==std::array<float,2>{.125f,-.25f},"Reenabled slot lost retained tail");
 }

 {
  vc::SignalGrid grid;
  grid.set(0,0,{vc::BlockType::Gain,true});
  vc::ParallelGrid engine;
  check(engine.configure(grid,{true,true,false,false}),"Tap test grid");
  vc::RowRouting routes;
  routes.rows[0].output=false;
  routes.rows[1].sources=2;
  routes.rows[1].sourceTaps[0]=0;
  engine.setRowRouting(routes);
  engine.prepareMixer(48000);
  engine.setSmoothSourceTaps(true);
  auto tick=[&](){return engine.processStereoFrame({.25f,-.5f},vc::ParallelGrid::Mode::Custom,
   [](auto,auto,auto,std::array<float,2> in){return std::array<float,2>{-in[0],-in[1]};});};
  tick();
  routes.rows[1].sourceTaps[0]=1;
  engine.setRowRouting(routes);
  for(int frame=1;frame<=480;++frame){
   if(frame==100){routes.rows[1].sourceTaps[0]=0;engine.setRowRouting(routes);}
   // The return starts from the mix at frame 99, then settles over 5 ms.
   const float weight=frame<100?frame/240.f:(99.f/240.f)*std::max(0.f,1.f-(frame-99)/240.f);
   const auto out=tick();
   check(near(out[0],.25f-.5f*weight)&&near(out[1],-.5f+weight),"Stereo tap blend or immediate return incorrect");
  }
 }

 {
  vc::SignalGrid grid;
  grid.set(0,0,{vc::BlockType::Gain,true});
  vc::ParallelGrid engine;
  check(engine.configure(grid,{true,true,false,false}),"Connection fixture grid");
  vc::RowRouting route;
  route.rows[0].output=false;
  route.rows[1].sources=2;
  route.rows[1].sourceTaps[0]=1;
  engine.setRowRouting(route);
  engine.prepareMixer(48000);
  engine.setSmoothSources(true);
  auto tick=[&]{return engine.processStereoFrame({.25f,-.5f},vc::ParallelGrid::Mode::Custom,
   [](auto,auto,auto,std::array<float,2> in){return std::array<float,2>{-in[0],-in[1]};});};
  check(tick()==std::array<float,2>{-.25f,.5f},"First connected source unexpectedly ramps");
  route.rows[1].sources=0;
  route.rows[1].sourceTaps[0]=0; // An atomic preset edit may also change the tap.
  engine.setRowRouting(route);
  for(int i=1;i<=240;++i){
   const auto out=tick();
   const float weight=(240-i)/240.f;
   check(near(out[0],-.25f*weight)&&near(out[1],.5f*weight),"Disconnect fade jumped to different tap or normalized away the fade");
  }
  route.rows[1].sources=1;
  engine.setRowRouting(route);
  check(near(tick()[0],.25f/240),"Direct input did not fade in");
 }
 std::cout<<"PASS: custom split/merge oracle, channel isolation, unity levels, invalid cycles, smooth polarity and mute\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
