class KFSurfaceAuditCommandlet extends Commandlet;

event int Main(string Parms)
{
    local int i;
    local array<string> Names;
    local Material Surface;
    local Texture Image;
    local MaterialSequence Sequence;
    local StaticMesh Mesh;

    Split(Parms, " ", Names);
    for (i = 0; i < Names.Length; ++i)
    {
        Surface = Material(DynamicLoadObject(Names[i], class'Material', true));
        if (Surface == None)
        {
            Mesh = StaticMesh(DynamicLoadObject(Names[i], class'StaticMesh', true));
            if (Mesh != None)
                Log("SLOTS " $ Names[i] $ " " $ Mesh.GetPropertyText("Materials"));
            continue;
        }
        Image = Texture(Surface);
        if (Image != None)
            Log("TEXTURE " $ Names[i] $ " " $ Image.bMasked $ " " $ Image.bAlphaTexture $ " " $ Image.bTwoSided);
        Sequence = MaterialSequence(Surface);
        if (Sequence != None)
            Log("SEQUENCE " $ Names[i] $ " Loop=" $ Sequence.Loop $ " Paused=" $ Sequence.Paused $
                " Action=" $ Sequence.GetPropertyText("TriggerAction") $
                " TotalTime=" $ Sequence.GetPropertyText("TotalTime") $
                " Items=" $ Sequence.GetPropertyText("SequenceItems"));
    }
    return 0;
}
