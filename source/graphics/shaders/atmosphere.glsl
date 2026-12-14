
float air_mass ( float cos_zenith ) {

    cos_zenith = clamp(cos_zenith, 0.0, 1.0);
    float z_deg = degrees(acos(cos_zenith));
    return 1.0 / (cos_zenith + 0.50572 * pow(96.07995 - z_deg, -1.6364));

}

vec3 sample_enviornment(void) /* AI GENERATED PBR SKY SHADER */ {

    const vec3  TAU_R                   = vec3(0.043, 0.100, 0.245);
    const vec3  TAU_M                   = vec3(0.030);
    const vec3  TAU_O                   = vec3(0.0104, 0.0300, 0.0014);
    const float SKY_EXPOSURE            = 16.0;

    const float MIE_EXTINCTION_SCALE    = 1.1;                              // @note extinction = scattering / 0.9, aerosols also absorb a bit
    const float MIE_G                   = 0.998;                            // @note Henyey-Greenstein anisotropy, closer to 1.0 = tighter glow around the sun
    const float MIE_DENOMINATOR_MIN     = 0.001;                            // @note keeps pow() base positive when looking straight at the sun
    const float AIR_MASS_DIFF_MIN       = 1e-3;                             // @note avoids divide by zero when view and sun air masses match

    const float HORIZON_FADE_START      = -0.06;                            // @note sun gone below this sun height
    const float HORIZON_FADE_END        = 0.04;                             // @note sun at full strength above this sun height

    const float TWILIGHT_START          = -0.25;                            // @note no glow below this sun height
    const float TWILIGHT_END            = -0.02;                            // @note full glow above this sun height
    const vec3  TWILIGHT_COLOR          = vec3(0.015, 0.035, 0.09);
    const float TWILIGHT_ZENITH_WEIGHT  = 0.4;                              // @note glow strength straight up
    const float TWILIGHT_HORIZON_GAIN   = 0.2;                              // @note extra glow added toward the horizon

    vec3 tau_ext = TAU_R + TAU_M * MIE_EXTINCTION_SCALE + TAU_O;
    vec3 sun_dir = -light_direction;

    float view_air_mass = air_mass(ray.direction.y);
    float sun_air_mass  = air_mass(sun_dir.y);
    float horizon_fade  = smoothstep(HORIZON_FADE_START, HORIZON_FADE_END, sun_dir.y);

    vec3 sun_transmittance = exp(-tau_ext * sun_air_mass) * horizon_fade;
    vec3 attenuated_sun    = vec3(1.0) * sun_transmittance;

    float cos_theta      = dot(ray.direction, sun_dir);
    float rayleigh_phase = 3.0 / (16.0 * PI) * (1.0 + cos_theta * cos_theta);

    float mie_phase = (1.0 - MIE_G * MIE_G)
        / (4.0 * PI * pow(max(1.0 + MIE_G * MIE_G - 2.0 * MIE_G * cos_theta, MIE_DENOMINATOR_MIN), 1.5));

    float d = view_air_mass - sun_air_mass;
    vec3 inscatter = (abs(d) < AIR_MASS_DIFF_MIN)
        ? view_air_mass * exp(-tau_ext * sun_air_mass)
        : view_air_mass * (exp(-tau_ext * sun_air_mass) - exp(-tau_ext * view_air_mass)) / (tau_ext * d);

    vec3 phase_term = TAU_R * rayleigh_phase + TAU_M * mie_phase;
    vec3 sky_color  = vec3(1.0) * phase_term * inscatter * SKY_EXPOSURE * horizon_fade;
    float twilight = smoothstep(TWILIGHT_START, TWILIGHT_END, sun_dir.y) * (1.0 - horizon_fade);
    sky_color += TWILIGHT_COLOR * twilight * (TWILIGHT_ZENITH_WEIGHT + TWILIGHT_HORIZON_GAIN * (1.0 - abs(ray.direction.y)));

    return aces_tonemap(sky_color);
    
}
