{
 load_parts();
 U *sheet=calloc(1280*720,4);
 if(!sheet)return 2;
 int faces[2][5]={{6,601,15,2,5},{31,524,12,3,15}};
 for(int r=0;r<2;r++)for(int j=0;j<5;j++){
  int key=faces[r][j],z=r?69:40;
  Layer v[16]={0};
  v[0]=(Layer){.id=67,.x=640,.y=360,.zx=100,.zy=100,.alpha=100,.visible=1};
  v[1]=(Layer){.id=200004+j,.face=key&255,.variation=key>>8,.x=640,.y=720*z/100+8,.zx=z,.zy=z,.alpha=100,.visible=1};
  compose(v);
  for(int y=0;y<(r?190:530);y++)memcpy(sheet+(y+530*r)*1280+256*j,title+y*1280+512,256*4);
 }
 fprintf(logfile,"SHEET_READY\n");fflush(logfile);
 while(appletMainLoop()){
  padUpdate(&pad);if(padGetButtonsDown(&pad)&HidNpadButton_Plus)break;
  U *p=framebufferBegin(&fb,&pitch);
  for(int y=0;y<720;y++)memcpy((char*)p+y*pitch,sheet+y*1280,5120);
  framebufferEnd(&fb);
 }
 free(sheet);framebufferClose(&fb);return 0;
}
