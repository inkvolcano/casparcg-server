

#include <core/frame/frame_transform.h>

#include <cmath>
#include <utility>

#include <boost/numeric/ublas/io.hpp>
#include <boost/numeric/ublas/matrix.hpp>
#include <boost/numeric/ublas/matrix_vector.hpp>
#include <boost/numeric/ublas/vector.hpp>

#include "matrix.h"

namespace caspar::accelerator::ogl {

t_matrix create_matrix(const double (&data)[3][3])
{
    t_matrix matrix(3, 3);
    for (int y = 0; y < 3; ++y) {
        for (int x = 0; x < 3; ++x)
            matrix(x, y) = data[y][x];
    }
    return matrix;
}

t_matrix get_vertex_matrix(const core::image_transform& transform, double aspect_ratio)
{
    using namespace boost::numeric::ublas;
    auto anchor_matrix =
        create_matrix({{1.0, 0.0, -transform.anchor[0]}, {0.0, 1.0, -transform.anchor[1]}, {0.0, 0.0, 1.0}});
    auto scale_matrix =
        create_matrix({{transform.fill_scale[0], 0.0, 0.0}, {0.0, transform.fill_scale[1], 0.0}, {0.0, 0.0, 1.0}});
    auto aspect_matrix      = create_matrix({{1.0, 0.0, 0.0}, {0.0, 1.0 / aspect_ratio, 0.0}, {0.0, 0.0, 1.0}});
    auto aspect_inv_matrix  = create_matrix({{1.0, 0.0, 0.0}, {0.0, aspect_ratio, 0.0}, {0.0, 0.0, 1.0}});
    auto rotation_matrix    = create_matrix({{std::cos(transform.angle), -std::sin(transform.angle), 0.0},
                                             {std::sin(transform.angle), std::cos(transform.angle), 0.0},
                                             {0.0, 0.0, 1.0}});
    auto translation_matrix = create_matrix(
        {{1.0, 0.0, transform.fill_translation[0]}, {0.0, 1.0, transform.fill_translation[1]}, {0.0, 0.0, 1.0}});

    return anchor_matrix * aspect_matrix * scale_matrix * rotation_matrix * aspect_inv_matrix * translation_matrix;
}

} // namespace caspar::accelerator::ogl
