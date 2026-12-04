%Envelope%:
  include_part:
    '''{
      #include <common/core/log.h>
      #include <common/core/math.h>
      #include <common/event/key_event.h>
      #include <common/event/pointer_event.h>
      #include <content/physics/body.h>
      #include <content/trait/camera.h>
      #include <content/object.h>
      #include <content/project.h>
      #include <content/scene.h>
    '''
  neck_part:
    '''{
      namespace fun_gate {

        extern Project g_project;

      } // namespace fun_gate
    '''
  val:
    '%onPostLoad':
      '''{(Scene* self)
        self->data_map().set("player", self->findByPath("./players/player"));
      '''
    '%onKeyPressed':
      '''{(Scene* self, KeyEvent* event)
        switch (event->type) {
          case KeyEventType::KEY_LEFT: {
            auto player = self->data_map().get<Object*>("player", nullptr);
            auto input_move_x = player->data_map().get("input_move_x", 0.f);
            input_move_x = math::clamp(input_move_x - 1.f, -1.f, 1.f);
            player->data_map().set("input_move_x", input_move_x);
            break;
          }
          case KeyEventType::KEY_RIGHT: {
            auto player = self->data_map().get<Object*>("player", nullptr);
            auto input_move_x = player->data_map().get("input_move_x", 0.f);
            input_move_x = math::clamp(input_move_x + 1.f, -1.f, 1.f);
            player->data_map().set("input_move_x", input_move_x);
            break;
          }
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
      '''
    '%onKeyReleased':
      '''{(Scene* self, KeyEvent* event)
        switch (event->type) {
          case KeyEventType::KEY_LEFT: {
            auto player = self->data_map().get<Object*>("player", nullptr);
            auto input_move_x = player->data_map().get("input_move_x", 0.f);
            input_move_x = math::clamp(input_move_x + 1.f, -1.f, 1.f);
            player->data_map().set("input_move_x", input_move_x);
            break;
          }
          case KeyEventType::KEY_RIGHT: {
            auto player = self->data_map().get<Object*>("player", nullptr);
            auto input_move_x = player->data_map().get("input_move_x", 0.f);
            input_move_x = math::clamp(input_move_x - 1.f, -1.f, 1.f);
            player->data_map().set("input_move_x", input_move_x);
            break;
          }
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
      '''
    '%onPointerPressed':
      '''{(Scene* self, PointerEvent* event)
        self->sendMessage("/", hashString64("~onPointerPressed"), event);
      '''