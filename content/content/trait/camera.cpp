#include "./camera.h"

#include <common/component/transform_matrix.h>
#include <common/core/assert.h>

#include "../object.h"
#include "../project.h"
#include "../scene.h"



namespace fun_gate {


constexpr TraitTypeHash kCameraTypeHash = hashString64("Camera");

extern Project g_project;


Camera::Camera ()
:projection_type_(ProjectionType::ORTHOGONAL)
,screen_rect_(0, 0, 1, 1)
,aspect_ratio_(1.f)
,fov_(40)
,near_distance_(0.1f)
,far_distance_(10000.f)
,is_dirty_(true)
{

}


TraitTypeHash Camera::type_hash () const {
    return kCameraTypeHash;
}


void Camera::setOrthogonal (Rectangle<float> const& screen_rect, float near, float far) {
    projection_type_ = ProjectionType::ORTHOGONAL;
    screen_rect_ = screen_rect;
    near_distance_ = near;
    far_distance_ = far;
    is_dirty_ = true;

    if (   
           screen_rect_[0] == 0.f
        && screen_rect_[1] == 0.f
        && screen_rect_[2] == 0.f
        && screen_rect_[3] == 0.f
    ) {
        auto hw = g_project.game_width () * 0.5f;
        auto hh = g_project.game_height() * 0.5f;
        screen_rect_[0] = -hw;
        screen_rect_[1] = -hh;
        screen_rect_[2] = g_project.game_width ();
        screen_rect_[3] = g_project.game_height();
    }
}


void Camera::setPerspective (float aspect_ratio, float fov, float near, float far) {
    projection_type_ = ProjectionType::PERSPECTIVE;
    aspect_ratio_ = aspect_ratio;
    fov_ = fov;
    near_distance_ = near;
    far_distance_ = far;
    is_dirty_ = true;
}


bool Camera::makePickingRay (
        glm::vec3& out_ray_start,
        glm::vec3& out_ray_dir,
        glm::vec2 const& window_pos
) const {
    auto window_width  = (float)g_project.window_width ();
    auto window_height = (float)g_project.window_height();
    if (window_width <= 0.0f || window_height <= 0.0f)
        return false;


    Rect<float> viewport;
    g_project.computeViewport(viewport);
    if (window_pos.x < viewport.x() || window_pos.x > viewport.w() || window_pos.y < viewport.y() || window_pos.y > viewport.h())
        return false;


    float ndc_x = (2.0f * window_pos.x) / viewport.w() - 1.0f;
    float ndc_y = 1.0f - (2.0f * window_pos.y) / viewport.h();

    glm::mat4 inv_vp = inv_view_matrix_ * inv_projection_matrix_;
    glm::vec4 near_pt = inv_vp * glm::vec4(ndc_x, ndc_y, 0.0f, 1.0f); 
    glm::vec4 far_pt  = inv_vp * glm::vec4(ndc_x, ndc_y, 1.0f, 1.0f);
    near_pt /= near_pt.w; 
    far_pt  /= far_pt.w;

    out_ray_start = glm::vec3(near_pt);
    out_ray_dir   = glm::normalize(glm::vec3(far_pt - near_pt));
    return true;
}


bool Camera::convertWindowPosToWorld (glm::vec3& out_world_pos, glm::vec2 const& window_pos, float distance) const {
    glm::vec3 ray_start, ray_dir;
    auto picked_ok = makePickingRay(ray_start, ray_dir, window_pos);
    if (picked_ok == false)
        return false;

    out_world_pos = ray_start + ray_dir * distance;
    return true;
}


void Camera::computeMatrices () {
    if (is_dirty_ == false)
        return;


    // projection
    switch (projection_type_) {
        case ProjectionType::ORTHOGONAL :
            _computeOrthogonalPrjMat();
            break;
        case ProjectionType::PERSPECTIVE:
            _computePerspectivePrjMat   ();
            break;
        default:
            LOG_ERROR("unhandled ProjectionType --- %d", projection_type_);
            return;
    }


    // view
    auto obj = owner();
    ASSERT(obj != nullptr, "owner is null");
    ASSERT(obj->scene() != nullptr, "owner's scene is null");

    auto trn_mat_cmp =
            (TransformMatrixComponent*)g_engine_api.Pool_get(obj->scene()->transform_matrix_component_pool(), obj->entity());
    ASSERT(trn_mat_cmp != nullptr, "TransformMatrixComponent is missing on camera entity");

    auto& world_mat = trn_mat_cmp->transform_matrix;
    glm::vec3 axis_x = glm::normalize(glm::vec3(world_mat[0]));
    glm::vec3 axis_y = glm::normalize(glm::vec3(world_mat[1]));
    glm::vec3 axis_z = glm::normalize(glm::vec3(world_mat[2]));
    glm::vec3 pos    = glm::vec3(world_mat[3]);

    inv_view_matrix_ = glm::mat4(1.0f);
    inv_view_matrix_[0] = glm::vec4(axis_x, 0.0f);
    inv_view_matrix_[1] = glm::vec4(axis_y, 0.0f);
    inv_view_matrix_[2] = glm::vec4(axis_z, 0.0f);
    inv_view_matrix_[3] = glm::vec4(pos,    1.0f);

    view_matrix_ = glm::inverse(inv_view_matrix_);


    is_dirty_ = false;
}


void Camera::_computeOrthogonalPrjMat () {
    float l = screen_rect_.x();
    float r = l + screen_rect_.width();
    float b = screen_rect_.y();
    float t = b + screen_rect_.height();
    float n = near_distance_;
    float f = far_distance_;

    projection_matrix_ = glm::orthoZO(l, r, b, t, n, f);
    inv_projection_matrix_ = glm::inverse(projection_matrix_);
}


void Camera::_computePerspectivePrjMat () {
    projection_matrix_ = glm::perspective(glm::radians(fov_), aspect_ratio_, near_distance_, far_distance_);
    inv_projection_matrix_ = glm::inverse(projection_matrix_);
}


} // namespace fun_gate