FuncMap:
  include_part:
    '''{
      #include <vector>

      #include <common/core/log.h>
      #include <common/core/math.h>
      #include <common/core/random.h>
      #include <common/core/random_picker.h>
      #include <common/event/gamepad_event.h>
      #include <common/event/key_event.h>
      #include <common/event/pointer_event.h>
      #include <common/engine_api.h>
      #include <content/physics/body.h>
      #include <content/trait/camera.h>
      #include <content/object.h>
      #include <content/project.h>
      #include <content/scene.h>
    '''
  neck_part:
    '''{
      namespace fun_gate {

        extern EngineAPI g_engine_api;
        extern Project g_project;

      } // namespace fun_gate

      using std::vector;
    '''

  'getPlatforms':
    '''{(Scene* self)->vector<Object*>*
      auto platforms_p = self->data_map().get("platforms").p<vector<Object*>>();
      if (platforms_p)
        return platforms_p;

      self->data_map().set("platforms", vector<Object*>{});
      auto& platforms = *self->data_map().get("platforms").p<vector<Object*>>();

      auto platforms_obj = self->findByPath("./platforms");
      for (auto p=platforms_obj->getFirstChild(); p; p=p->getNextSibling())
        platforms.push_back(p);

      return &platforms;
    '''

  '%onPostLoad':
    '''{(Scene* self)
      self->data_map().set("player", self->findByPath("./players/player"));

      getPlatforms(self);
    '''
  '%onKeyPressed':
    '''{(Scene* self, KeyEvent* event)
      switch (event->type) {
        case KeyEventType::KEY_LEFT:
          self->data_map().set("key_left_pressed", true);
          break;
        case KeyEventType::KEY_RIGHT:
          self->data_map().set("key_right_pressed", true);
          break;
        case KeyEventType::KEY_DOWN: {
          auto player = self->data_map().get<Object*>("player", nullptr);
          player->data_map().set("input_down", true);
          break;
        }
        case KeyEventType::KEY_SPACE: {
          auto player = self->data_map().get<Object*>("player", nullptr);
          player->data_map().set("input_jump", true);
          break;
        }
      }

      // compute input_move_x
      float input_move_x = 0.f;
      if (self->data_map().get("key_left_pressed", false))
        input_move_x += -1.f;
      if (self->data_map().get("key_right_pressed", false))
        input_move_x += 1.f;
      auto player = self->data_map().get<Object*>("player", nullptr);
      player->data_map().set("input_move_x", input_move_x);
    '''
  '%onKeyReleased':
    '''{(Scene* self, KeyEvent* event)
      switch (event->type) {
        case KeyEventType::KEY_LEFT:
          self->data_map().set("key_left_pressed", false);
          break;
        case KeyEventType::KEY_RIGHT:
          self->data_map().set("key_right_pressed", false);
          break;
        case KeyEventType::KEY_DOWN: {
          auto player = self->data_map().get<Object*>("player", nullptr);
          player->data_map().set("input_down", false);
          break;
        }
        case KeyEventType::KEY_SPACE: {
          auto player = self->data_map().get<Object*>("player", nullptr);
          player->data_map().set("input_jump", false);
          break;
        }
      }

      // compute input_move_x
      float input_move_x = 0.f;
      if (self->data_map().get("key_left_pressed", false))
        input_move_x += -1.f;
      if (self->data_map().get("key_right_pressed", false))
        input_move_x += 1.f;
      auto player = self->data_map().get<Object*>("player", nullptr);
      player->data_map().set("input_move_x", input_move_x);
    '''
  '%onPointerPressed':
    '''{(Scene* self, PointerEvent* event)
      //self->sendMessage("/", hashString64("~onPointerPressed"), event);
      //g_engine_api.test();
    '''
  '%onUpdate':
    '''{(Scene* self, float delta_time)
      auto& pad_stat = g_project.gamepad_states()[0];
      if (pad_stat.is_connected) {
        auto player = self->data_map().get<Object*>("player", nullptr);
        //auto input_move_x = player->data_map().get("input_move_x", 0.f  );
        auto input_down   = player->data_map().get("input_down"  , false);
        auto input_jump   = player->data_map().get("input_jump"  , false);

        auto input_move_x = pad_stat.axes[(size_t)GamepadAxis::AXIS_LEFT_X];
        if (pad_stat.down_mask & (uint16_t)GamepadButton::BTN_DPAD_LEFT)
          input_move_x += -1.f;
        if (pad_stat.down_mask & (uint16_t)GamepadButton::BTN_DPAD_RIGHT)
          input_move_x +=  1.f;
        player->data_map().set("input_move_x", input_move_x);

        player->data_map().set("input_down", input_down || (pad_stat.down_mask & (uint16_t)GamepadButton::BTN_DPAD_DOWN) != 0);
        player->data_map().set("input_jump", input_jump || (pad_stat.pressed_mask & ((uint16_t)GamepadButton::BTN_A | (uint16_t)GamepadButton::BTN_B)) != 0);
      }
    '''
  'findLowestPlatform':
    '''{(Scene* self)->Object*
      auto& platforms = *getPlatforms(self);
      auto screen_bottom = self->main_camera_obj()->position().y + g_project.game_height() * -0.5f;
      Object* lowest = nullptr;
      float lowest_y = self->main_camera_obj()->position().y + g_project.game_height() * 0.5f;
      for (auto p : platforms) {
        auto is_alive = p->is_active_self() == true && p->position().y > screen_bottom;
        auto p_y = p->position().y;
        if (is_alive && p_y < lowest_y) {
          lowest   = p;
          lowest_y = p_y;
        }
      }

      return lowest;
    '''
  'pickInactivePlatform':
    '''{(Scene* self, RandomPicker* picker)->Object*

      auto& platforms = *getPlatforms(self);
      
      while (true) {
        auto idx = picker->pick();
        if (idx < 0)
          return nullptr;

        auto p = platforms[idx];
        if (p->is_active_self() == false)
          return p;
      }

      return nullptr;
    '''
  '~placePlatforms':
    '''{(Scene* self)

      auto last_placed_platform_y       = self->data_map().get("last_placed_platform_y"      ,    0.f);
      auto max_platform_dy_above_screen = self->data_map().get("max_platform_dy_above_screen",  300.f);
      auto goal_height                  = self->data_map().get("goal_height"                 , 1000.f);

      auto camera_y = self->main_camera_obj()->position().y;
      auto max_platform_y = math::min(camera_y + g_project.game_height() * 0.5f + max_platform_dy_above_screen, goal_height);
      if (last_placed_platform_y > max_platform_y)
        return;

      auto min_platform_dy_below_screen = self->data_map().get("min_platform_dy_below_screen", -300.f);


      // inactivate platforms below screen
      auto& platforms = *getPlatforms(self);
      auto min_platform_y = camera_y + g_project.game_height() * -0.5f + min_platform_dy_below_screen;
      for (auto p : platforms) {
        auto need_inactivate = p->is_active_self() == true && p->position().y < min_platform_y;
        if (need_inactivate) {
          p->is_active_self(false);
          // LOG("inactivate platform --- %s", p->name().c_str());
        }
      }


      // place platforms
      float x = self->data_map().get("last_placed_platform_x",   0.f);
      float y = last_placed_platform_y;
      auto platforms_obj = self->findChild("platforms");
      float gap_min_x = platforms_obj->data_map().get("gap_min_x", 100.f);
      float gap_max_x = platforms_obj->data_map().get("gap_max_x", 150.f);
      float gap_min_y = platforms_obj->data_map().get("gap_min_y",  50.f);
      float gap_max_y = platforms_obj->data_map().get("gap_max_y", 100.f);
      float gap_xscl = self->data_map().get("last_placed_platform_gap_xscl", 1.f);
      RandomPicker picker(platforms.size());

      do {
        auto gap_x = Random::draw(gap_min_x, gap_max_x) * gap_xscl;
        auto gap_y = Random::draw(gap_min_y, gap_max_y);


        Object* platform = nullptr;
        if (y + gap_y >= goal_height)
          platform = self->findChild("final_platform")->getFirstChild();
        else
          platform = pickInactivePlatform(self, &picker);

        if (platform == nullptr)
          break;


        auto next_x = x + gap_x;
        auto bg_end = (g_project.game_width() - platform->data_map().get("width", 100.f)) * 0.5f;
        if (next_x < -bg_end || next_x > bg_end) {
          gap_xscl *= -1.f;
          continue;
        }

        x = next_x;
        y += gap_y;

        platform->position(x, y, 0);
        platform->is_active_self(true);
        // LOG("place platform --- %s", platform->name().c_str());

      }while (y < max_platform_y);


      self->data_map().set("last_placed_platform_x"       , x       );
      self->data_map().set("last_placed_platform_y"       , y       );
      self->data_map().set("last_placed_platform_gap_xscl", gap_xscl);
    '''