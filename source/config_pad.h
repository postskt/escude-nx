static void config_pad(int k){
 if(!k)return;
 if(section==5||reset_prompt){config_input(k);return;}
 int n=section==3?ROLE_GAIN+item:config_option(section,item);
 if(adjusting){
  if(k&(FA|FB)){
   if(k&FB){opt[n]=original_value;apply_options();}
   adjusting=0;ui_sound(k&FB?SYS_NO:SYS_YES);
  }else if(k&(FL|FR)){
   if(section==3)role_input(k&FL?FQ:FO);
   else config_input(k&(FL|FR));
  }else if(section==3&&(k&FY))role_input(FA);
  return;
 }
 if(k&(FB|FP|FN)){config_input(k);return;}
 if(k&(FL|FR|FU|FD)){
  if(section==3)role_input(k);else move_focus(k);
  return;
 }
 if(k&FA){
  if(is_switch(n))config_input(FA);
  else {original_value=opt[n];adjusting=1;ui_sound(SYS_CLICK);}
 }else if(section==3&&(k&(FX|FY)))role_input(k&FY?FA:FX);
}
