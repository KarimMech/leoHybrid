package leohybrid;

network LEOConstellation
{
    parameters:
        int planes = default(5);
        int satsPerPlane = default(20);
        int numTiles = default(10);
        @display("bgb=1500,900;bgl=2");

    submodules:
        // Satellites laid out as a matrix: one row per orbital plane.
        // "p=x,y,matrix,cols,xdist,ydist"
        sat[planes * satsPerPlane]: AgentSat {
            parameters:
                planeIndex = int(index / parent.satsPerPlane);
                satIndexInPlane = index % parent.satsPerPlane;
                @display("p=90,80,matrix,20,68,95;t=P$planeIndex;is=vs");
        }

        // Domain controllers in a row underneath the constellation.
        domCtrl[numTiles]: DomainController {
            parameters:
                tileId = index;
                @display("p=120,660,row,140;t=tile $tileId,t");
        }

        geo: GeoController {
            @display("p=750,810;i=block/control,gold;t=GEO controller,t");
        }

    connections allowunconnected:
        // Domain controllers <-> GEO.  Loop order guarantees that
        // fromDomain[i] and toDomain[i] both belong to domCtrl[i].
        for i = 0..numTiles-1 {
            domCtrl[i].toGeo --> geo.fromDomain++;
            geo.toDomain++ --> domCtrl[i].fromGeo;
        }

        // Satellites <-> domain controllers.  Because both gates are appended
        // in the same iteration, fromSats[k] and toSats[k] face the same sat.
        for i = 0..planes * satsPerPlane - 1 {
            sat[i].ctrlOut --> domCtrl[i % numTiles].fromSats++;
            domCtrl[i % numTiles].toSats++ --> sat[i].ctrlIn;
        }
}
