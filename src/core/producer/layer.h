/*
 * Copyright (c) 2011 Sveriges Television AB <info@casparcg.com>
 *
 * This file is part of CasparCG (www.casparcg.com).
 *
 * CasparCG is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * CasparCG is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with CasparCG. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Robert Nagy, ronag89@gmail.com
 */

#pragma once

#include "frame_producer.h"

#include "../fwd.h"
#include "../monitor/monitor.h"

#include <common/memory.h>

#include <memory>

namespace caspar { namespace core {

class item_transform;
class tweened_transform;

class layer final
{
    layer(const layer&);
    layer& operator=(const layer&);

  public:
    explicit layer(const core::video_format_desc format_desc);
    layer(layer&& other);

    layer& operator=(layer&& other);

    void swap(layer& other);

    /**
     * When given a transform, the item is drawn with that instead of the transform of the layer
     */
    void load(spl::shared_ptr<frame_producer> producer,
              bool                            preview,
              bool                            auto_play = false,
              std::shared_ptr<item_transform> transform = nullptr);
    void play();
    void preview();
    void pause();
    void resume();
    void stop();

    /**
     * Progress the animations of the transforms that belong to items
     */
    void tick_transforms();

    /**
     * Get the next frame. If has_placed() is true for the frame, then it already includes the transforms of the items and
     * of the layer. Otherwise the transform of the layer has to be applied to it.
     */
    draw_frame receive(const video_field field, int nb_samples);
    draw_frame receive_background(const video_field field, int nb_samples);

    core::monitor::state state() const;

    spl::shared_ptr<frame_producer> foreground() const;
    spl::shared_ptr<frame_producer> background() const;
    bool                            has_background() const;

    /**
     * The transform of the item in the foreground, or null if that uses the transform of the layer
     */
    std::shared_ptr<item_transform> foreground_transform() const;

    /**
     * Tell the layer about its current transform. This is needed when an item which uses it is in a transition together
     * with an item which has its own.
     */
    void layer_transform(const tweened_transform& transform);

  private:
    struct impl;
    spl::shared_ptr<impl> impl_;
};

}} // namespace caspar::core
