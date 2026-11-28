// 自動で作ったファイル。手で直さない（tools/gen_fx_templates.py が作る）。
    if (look_eye_parallax > 0.0) { // 瞳の視差
    float2 eyeAt = lookEye(uv, look_eye_u, look_eye_v, look_eye_radius, look_eye_mirror, look_eye2_u, look_eye2_v);
    float eyeIn = saturate(1.0 - dot(eyeAt, eyeAt)); // 縁では動かさない
    // 顔の正面から見たときは絵を動かさない（瞳の面は外を向いているので、V をそのまま使うと寄り目になる）。
    float3 eyeGaze = V - look_eyeFront;
    float2 eyeSee = float2(dot(eyeGaze, lookTangent(N, P, uv, 0.0)), dot(eyeGaze, lookTangent(N, P, uv, 1.0)));
    // 動く量は半径の半分まで。縁で 0 になるので、瞳の絵の外は拾わない。
    float2 eyeMove = eyeSee * (look_eye_parallax * 4.0 / max(dot(N, V), 0.35));
    eyeMove *= min(1.0, 0.5 / max(length(eyeMove), 0.0001));
    uv -= eyeMove * (look_eye_radius * eyeIn);
    }
    if (look_eye_wobble > 0.0) { // ハイライトのゆれ
    float wobbleAt = lookTime * 6.2831853 * look_eye_wobble_speed;
    uv += float2(sin(wobbleAt + uv.y * 9.0), cos(wobbleAt * 1.37 + uv.x * 7.0)) * (0.02 * look_eye_wobble * look_eye_radius);
    }
