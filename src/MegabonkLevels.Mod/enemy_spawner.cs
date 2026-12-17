using System;
using System.Text.Json.Nodes;
using Assets.Scripts.Actors;
using Assets.Scripts.Actors.Enemies;
using Assets.Scripts.Actors.Player;
using Assets.Scripts.Managers;
using UnityEngine;

namespace MegabonkLevels;

// Places an EnemyData by name in front of the camera so actor sizes can be framed on demand.
public static class EnemySpawner
{
    private const float LateralSpacing = 4f;

    public static JsonObject Spawn(SpawnEnemyArgs args)
    {
        var manager = EnemyManager.Instance
            ?? throw new InvalidOperationException("spawn-enemy: no enemy manager in the scene");
        var player = MyPlayer.Instance ?? throw new InvalidOperationException("spawn-enemy: no player: start a run first");
        var data = Find(args.Name);

        var forward = Camera.main != null ? Camera.main.transform.forward : player.transform.forward;
        forward.y = 0f;
        forward = forward.sqrMagnitude > 1e-4f ? forward.normalized : Vector3.forward;
        var right = Vector3.Cross(Vector3.up, forward);
        var flag = args.Boss ? EEnemyFlag.Boss : 0;

        var spawned = new JsonArray();
        for (var i = 0; i < args.Count; i++)
        {
            var offset = args.Lateral + (i - (args.Count - 1) / 2f) * LateralSpacing;
            var position = player.transform.position + forward * args.Distance + right * offset;
            var enemy = manager.SpawnEnemy(data, position, 0, true, flag, false, 1f);
            spawned.Add(new JsonObject
            {
                ["id"] = enemy != null ? enemy.id : -1,
                ["position"] = new JsonArray(position.x, position.y, position.z),
            });
        }

        return new JsonObject { ["name"] = data.name, ["count"] = args.Count, ["boss"] = args.Boss, ["enemies"] = spawned };
    }

    private static EnemyData Find(string name)
    {
        foreach (var data in Resources.FindObjectsOfTypeAll<EnemyData>())
        {
            if (data != null && string.Equals(data.name, name, StringComparison.OrdinalIgnoreCase))
            {
                return data;
            }
        }

        throw new ArgumentException($"spawn-enemy: no EnemyData named '{name}'");
    }
}
