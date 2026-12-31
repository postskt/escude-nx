{
 load_parts();audio_init();option_read();apply_options();
 int state_fd=0,focus=0,dirty=1;
 U tick=0;uint64_t entry_ms=0;
 while(appletMainLoop()){
  padUpdate(&pad);u64 down=padGetButtonsDown(&pad);
  music_tick();audio_tick();
  if(down&HidNpadButton_Plus)break;
  if((down&HidNpadButton_B)&&state_fd){
   silence_scene();music_play(-1,0,0);audio_event(3,-1);
   state_fd=0;focus=fd_route?fd_route-1:0;dirty=1;down=0;
  }
  if(state_fd==0||state_fd==2){
   int size=state_fd?choice_count:FD_ROUTE_COUNT;
   if(down&(HidNpadButton_Left|HidNpadButton_Up))focus=(focus+size-1)%size;
   if(down&(HidNpadButton_Right|HidNpadButton_Down))focus=(focus+1)%size;
  }
#ifdef FD_CN
  if(state_fd==1&&(down&HidNpadButton_A)&&finish_line())down=0;
#endif
  if((down&HidNpadButton_A)&&state_fd!=3){
   int ok=1;
   if(!state_fd){
    fd_route=focus+1;audio_bgm=audio_se=-1;scene_serial=0;
    ok=start()&&fd_profile;
    fprintf(logfile,"FD_START route=%u ok=%d\n",fd_route,ok);
   }else if(state_fd==2)ok=choose(focus);
   int r=ok?advance():-1;
   if(r==1){
    state_fd=1;compose(layers);entry_ms=answer_now();
#ifdef FD_CN
    Page line={.id=frames[depth].id,.mid=frames[depth].mid,.name=speaker};
    if(!load_text(&line,0)){state_fd=3;continue;}
    prepare_type();
#endif
    page_voice_fx=cue.cv_fx;
    audio_event(3,voice?(int)voice:cue.clip?(int)cue.clip:-1);
    fprintf(logfile,"FD_PAGE %u %u\n",frames[depth].id,frames[depth].mid);
   }else if(r==2){state_fd=2;focus=0;
#ifdef FD_CN
    if(!read_answers())state_fd=3;
#endif
   }
   else{fprintf(logfile,"FD_STOP result=%d\n",r);state_fd=r?3:0;dirty=1;focus=0;silence_scene();music_play(-1,0,0);}
   fflush(logfile);
  }
  if(!state_fd&&dirty){
   memset(title,0,1280*720*4);current_filter=0;
   for(int i=0;i<4;i++)scaled(title,-1500001-i,640,325+(i==0?35:0),1,255,100,100);
   dirty=0;
  }
  if(state_fd==1&&anim_end){
   U elapsed=(U)(answer_now()-entry_ms);
   Layer live[16];sample_moves(live,layers,elapsed);compose(live);
   if(elapsed>=anim_end)anim_end=0;
  }
  U stride;U *p=framebufferBegin(&fb,&stride);
  if(stride==5120){
   memcpy(p,title,1280*720*4);
   if(state_fd==1||state_fd==2)motion(p,layers,tick);
   Sprite *labels=find_sprite(-1500100);
#ifdef FD_CN
   if(state_fd==2){answer=focus;draw_answers(p);}
   else if(state_fd==1){
    type_tick(armTicksToNs(armGetSystemTick())/1000000ULL,0);
    draw_text(p,0,0,0,255);
   }else
#endif
   if(!state_fd||state_fd==2){
    int size=state_fd?choice_count:FD_ROUTE_COUNT;
    for(int j=0;j<size;j++)
     crop(p,labels,640-size*152+j*304,625,0,60*((state_fd?3:0)+j+(j==focus?6:0)),300,60,255,0);
   }else if(state_fd==1){
    int vals[]={frames[depth].id,frames[depth].mid};
    for(int i=0;i<2;i++)for(int j=0;j<4;j++){
     crop(p,labels,24+120*i+24*(3-j),665,24*(vals[i]%10),720,24,40,255,0);
     vals[i]/=10;
    }
   }else crop(p,labels,490,620,0,760,300,60,255,0);
  }
  framebufferEnd(&fb);tick++;
 }
 audio_close();free(title);framebufferClose(&fb);return 0;
}
