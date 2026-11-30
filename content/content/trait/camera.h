#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/getset.h>
#include <common/core/rectangle.h>

#include "./trait.h"



namespace fun_gate {


class Camera : public Trait {
public: // get/set
    GETTER(float, near_distance)
    GETTER(float, far_distance)
    GETTER_CONST(glm::mat4&, projection_matrix)
    GETTER_CONST(glm::mat4&, inv_projection_matrix)
    GETTER_CONST(glm::mat4&, view_matrix)
    GETTER_CONST(glm::mat4&, inv_view_matrix)
    GETTER(bool, is_dirty)

    inline glm::vec3 forward () const {
        return -glm::vec3(inv_view_matrix_[2]);
    }
    inline glm::vec3 right () const {
        return glm::vec3(inv_view_matrix_[0]);
    }
    inline glm::vec3 up () const {
        return glm::vec3(inv_view_matrix_[1]);
    }


public: // methods
    Camera ();

    virtual TraitTypeHash type_hash () const override;

    void setOrthogonal (Rectangle<float> const& screen_rect, float near, float far);

    void setPerspective (float aspect_ratio, float fov, float near, float far);

    bool makePickingRay (
        glm::vec3& out_ray_start,
        glm::vec3& out_ray_dir,
        glm::vec2 const& window_pos
    ) const;

    bool convertWindowPosToWorld (glm::vec3& out_world_pos, glm::vec2 const& window_pos, float distance) const;

    void computeMatrices ();


private: // vars
    ProjectionType projection_type_;

    Rectangle<float> screen_rect_;      // used when orthogonal
    float            aspect_ratio_;     // used when perspective
    float            fov_;              // used when perspective
    float            near_distance_;
    float            far_distance_;

    glm::mat4 projection_matrix_;
    glm::mat4 inv_projection_matrix_;

    glm::mat4 view_matrix_;
    glm::mat4 inv_view_matrix_;

    bool is_dirty_;


private: // methods
    void _computeOrthogonalPrjMat ();
    void _computePerspectivePrjMat ();
};


} // namespace fun_gate