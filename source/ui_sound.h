enum {TIT_CURSOR,TIT_CLICK,SYS_CURSOR,SYS_CLICK,TIT_START,SYS_CHECK,SYS_YES,SYS_NO,SYS_NOTICE};
static void ui_sound(int id){
 // Long title transitions and notices must survive subsequent cursor clicks.
 audio_event(id==TIT_START?4:id==SYS_NOTICE?5:2,id);
}
static int file_controls(int keys,int page){
 int old=modal,question=asking(),focus=cell,option=tool,previous=tab;
 int answer=yes,checked=checkmark,mode=files;
 int result=file_input(keys,page);
 if(!keys)return result;
 if(question&&!modal && (keys&FB))ui_sound(SYS_NO);
 else if(question&&(keys&FA))ui_sound(yes?SYS_YES:SYS_NO);
 else if(!old&&asking())ui_sound(SYS_CHECK);
 else if(focus!=cell||answer!=yes||checked!=checkmark||
         (option>=0&&tool>=0&&option!=tool))ui_sound(SYS_CURSOR);
 else if((keys&(FA|FB))||mode!=files||previous!=tab||option!=tool)ui_sound(SYS_CLICK);
 if(modal&&modal!=old&&!asking())ui_sound(SYS_NOTICE);
 return result;
}
