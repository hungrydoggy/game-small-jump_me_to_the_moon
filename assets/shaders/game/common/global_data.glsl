#ifndef GLOBAL_DATA
#define GLOBAL_DATA



uniform GlobalData {
  uint window_width;
  uint window_height;
  uint screen_width;
  uint screen_height;
  mat4 projview_mat;
  mat4 inv_proj_mat;
} global_data;



#endif  // #ifndef GLOBAL_DATA