// Parameter block, parameter map and parameter IDs of the GhostTrails modifier.
// Kept free of any includes, so that the Qt UI code can use the IDs without pulling in the 3ds Max headers of the modifier.
// The GhostTrails class derives from GTParamIds, so the IDs are still available as GhostTrails::pb_xxx.
#pragma once

struct GTParamIds
{
	// Parameter block ID
	enum GTParamType { ghosttrails_params };

	// Parameter map (rollup) IDs
	enum GTRollupType
	{
		ghosttrails_map_main,
		ghosttrails_map_meshparams,
		ghosttrails_map_apply,
		ghosttrails_particle,
		NUM_ROLLUPS
	};

	// Parameter IDs. The order of the first four is part of the file format and must not change.
	enum
	{
		pb_frames = 0,       // published - must not change
		pb_segments = 1,     // published - must not change
		pb_flipnormals = 2,  // published - must not change
		pb_splinesteps = 3,  // published - must not change

		pb_type,
		pb_userange,
		pb_startframe,
		pb_endframe,
		pb_segsperframe,
		pb_urepeat,

		pb_apply_tex_b,        // transient - order not important, put last
		pb_apply_tex_edit,     // transient - order not important, put last
		pb_apply_tex_vrepeat,  // transient - order not important, put last
		pb_apply_fade_b,       // transient - order not important, put last
		pb_apply_fade_mp,      // transient - order not important, put last

		pb_particle_trails_b,  // Use particle system (yes/no)
		pb_particle_node,      // Particle system node

		pb_generate_map,  // normal UV mapping
		pb_generate_age_map,

		pb_useallpf,     // use all pflow event checkbox
		pb_pfeventlist,  // list of pflow events

		pb_skippart,   // every n'th particle
		pb_startpart,  // start at particle n

		pb_maptype,  // String or Stretch Mapping
		pb_nummtls,  // Number of material IDs

		pb_segsperframe_render,     // segments/frame value when rendering.
		pb_segsperframe_render_on,  // whether the render-time segments value should be used.

		pb_splinesteps_render_DEPRECATED,  // DO NOT USE
		pb_splinesteps_render_on,          // whether the render-time spline steps value should be used.
		pb_splinesteps_render,             // spline steps value to use while rendering.

		pb_use_pflow_mtlids,  // Use Particle Flow material IDs (added in 3dsmax2018).

		pb_follow_path,  // Orient the shape along the particle path, also for sources with particle orientation (Particle Flow, tyFlow).

		pb_smooth  // One smoothing group for the whole mesh (on, the look of the earlier versions) or the groups from the smooth flags of the shape.
	};
};
