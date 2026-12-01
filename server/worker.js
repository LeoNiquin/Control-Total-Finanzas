const PLAN_SCHEMA = {
  type: "object",
  additionalProperties: false,
  properties: {
    summary: { type: "string" },
    slots: {
      type: "array",
      maxItems: 5,
      items: {
        type: "object",
        additionalProperties: false,
        properties: {
          pluginId: { type: "string" },
          enabled: { type: "boolean" },
          parameters: {
            type: "array",
            maxItems: 24,
            items: {
              type: "object",
              additionalProperties: false,
              properties: {
                parameterId: { type: "string" },
                normalizedValue: { type: "number", minimum: 0, maximum: 1 }
              },
              required: ["parameterId", "normalizedValue"]
            }
          }
        },
        required: ["pluginId", "enabled", "parameters"]
      }
    }
  },
  required: ["summary", "slots"]
};

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" }
  });
}

export default {
  async fetch(request, env) {
    if (request.method !== "POST") return json({ error: "method_not_allowed" }, 405);
    const url = new URL(request.url);
    if (url.pathname !== "/v1/chain/plan") return json({ error: "not_found" }, 404);

    if (!env.OPENAI_API_KEY || !env.NIQ_CLIENT_TOKEN)
      return json({ error: "server_not_configured" }, 503);

    const auth = request.headers.get("authorization") || "";
    if (auth !== `Bearer ${env.NIQ_CLIENT_TOKEN}`)
      return json({ error: "unauthorized" }, 401);

    if (!env.AI_LIMITS) return json({ error: "rate_limit_store_missing" }, 503);
    const ip = request.headers.get("cf-connecting-ip") || "unknown";
    const limitKey = `minute:${ip}`;
    const current = Number(await env.AI_LIMITS.get(limitKey) || "0");
    if (current >= 12) return json({ error: "rate_limited" }, 429);
    await env.AI_LIMITS.put(limitKey, String(current + 1), { expirationTtl: 60 });

    let body;
    try { body = await request.json(); }
    catch { return json({ error: "invalid_json" }, 400); }

    const prompt = typeof body.prompt === "string" ? body.prompt.trim().slice(0, 2000) : "";
    const plugins = Array.isArray(body.plugins) ? body.plugins.slice(0, 150) : [];
    if (!prompt) return json({ error: "prompt_required" }, 400);

    const input = [
      "Eres el ingeniero de sonido de NIQ STAR CHAIN AI.",
      "Diseña una cadena vocal para el objetivo descrito.",
      "Solo puedes elegir plugins y parametros que existan en el catalogo recibido.",
      "No inventes IDs. Usa como maximo cinco espacios y devuelve valores normalizados entre 0 y 1.",
      "Si no hay plugin apropiado, devuelve slots vacios. Prioriza ajustes vocales seguros y moderados.",
      "No afirmes que clonas exactamente la voz de un artista; describe caracteristicas de produccion.",
      JSON.stringify({ prompt, plugins })
    ].join("\n");

    let upstream;
    try {
      upstream = await fetch("https://api.openai.com/v1/responses", {
        method: "POST",
        headers: {
          "authorization": `Bearer ${env.OPENAI_API_KEY}`,
          "content-type": "application/json"
        },
        body: JSON.stringify({
          model: env.OPENAI_MODEL || "gpt-6.2-astra",
          input,
          text: {
            format: {
              type: "json_schema",
              name: "niq_vocal_chain_plan",
              strict: true,
              schema: PLAN_SCHEMA
            }
          }
        })
      });
    } catch {
      return json({ error: "upstream_unavailable" }, 502);
    }

    if (!upstream.ok) {
      const detail = (await upstream.text()).slice(0, 500);
      return json({ error: "ai_request_failed", detail }, 502);
    }

    const response = await upstream.json();
    const outputText = response.output_text;
    if (typeof outputText !== "string" || !outputText)
      return json({ error: "empty_ai_response" }, 502);

    let plan;
    try { plan = JSON.parse(outputText); }
    catch { return json({ error: "invalid_ai_plan" }, 502); }

    if (!plan || !Array.isArray(plan.slots) || plan.slots.length > 5)
      return json({ error: "invalid_plan_shape" }, 502);

    // Treat model output as untrusted: every plugin and parameter must exist
    // in the exact catalog supplied by the client before it can be returned.
    const catalogById = new Map();
    for (const item of plugins) {
      if (!item || typeof item.pluginId !== "string" || !item.pluginId.trim()) continue;
      const parameterIds = new Set(
        (Array.isArray(item.parameters) ? item.parameters : [])
          .filter(p => p && typeof p.parameterId === "string" && p.parameterId.trim())
          .map(p => p.parameterId)
      );
      catalogById.set(item.pluginId, parameterIds);
    }

    const seenPlugins = new Set();
    const safeSlots = [];
    for (const slot of plan.slots) {
      if (!slot || typeof slot.pluginId !== "string" || seenPlugins.has(slot.pluginId)) continue;
      const allowedParameters = catalogById.get(slot.pluginId);
      if (!allowedParameters) continue;
      seenPlugins.add(slot.pluginId);

      const seenParameters = new Set();
      const safeParameters = [];
      for (const parameter of (Array.isArray(slot.parameters) ? slot.parameters : [])) {
        if (!parameter || typeof parameter.parameterId !== "string" ||
            !allowedParameters.has(parameter.parameterId) ||
            seenParameters.has(parameter.parameterId) ||
            !Number.isFinite(parameter.normalizedValue)) continue;
        seenParameters.add(parameter.parameterId);
        safeParameters.push({
          parameterId: parameter.parameterId,
          normalizedValue: Math.max(0, Math.min(1, parameter.normalizedValue))
        });
        if (safeParameters.length >= 24) break;
      }
      safeSlots.push({
        pluginId: slot.pluginId,
        enabled: slot.enabled === true,
        parameters: safeParameters
      });
      if (safeSlots.length >= 5) break;
    }

    return json({ plan: { summary: String(plan.summary || "").slice(0, 1000), slots: safeSlots } });
  }
};
