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
 */
#pragma once

#include "../frame/frame_transform.h"
#include "frame_producer.h"

#include <common/memory.h>

namespace caspar { namespace core {

/**
 * A transform which belongs to an item (a producer on a layer) instead of to the layer.
 * It comes and goes with the item, and during a transition the outgoing and incoming items each keep their own.
 *
 * Once it is given to a stage, this must only be used from the thread of the stage.
 */
class item_transform final
{
    tweened_transform tween_;
    bool              started_ = false;

  public:
    item_transform() = default;
    explicit item_transform(tweened_transform tween, bool started);

    /**
     * Any animation starts when the item starts to play, so this does nothing before then
     */
    void tick();

    /**
     * Start the animation, unless that is already done
     */
    void start();

    /**
     * Get the transform for drawing a frame of the item. This starts the animation when the item is playing, and not
     * when it shows a still of its first frame after a LOAD.
     */
    frame_transform fetch_for_frame(bool playing);

    tweened_transform&       tween() { return tween_; }
    const tweened_transform& tween() const { return tween_; }
};

/**
 * Make the producer place all of its frames with the transform.
 * For a transition, this is done to the destination and not to the transition itself, unless asked for the whole.
 */
spl::shared_ptr<frame_producer> create_placed_producer(const spl::shared_ptr<frame_producer>& producer,
                                                       const spl::shared_ptr<item_transform>& transform,
                                                       bool                                   whole = false);

/**
 * Get the original producer from one made by create_placed_producer. Any other producer is returned unchanged.
 */
spl::shared_ptr<frame_producer> unwrap_placed_producer(const spl::shared_ptr<frame_producer>& producer);

}} // namespace caspar::core
