import java.nio.file.Path;
import java.security.Permission;
import java.util.ArrayList;
import java.util.List;
import java.util.Set;
import java.util.TreeSet;

/** Finite authored operands around unchanged original Button and World bodies. */
public final class ButtonObservation {
    static final int X = 12, Y = 64, Z = 8;
    static final List<Object> events = new ArrayList<>();
    static int rows;
    static fd world;
    static uu button;
    static TreeSet<?> ordered;
    static Set<?> membership;

    static void need(boolean value, String message) {
        MetadataSetObservation.need(value, message);
    }
    static void cell(int x, int z, int id, int metadata) {
        lm chunk = MetadataSetObservation.chunk;
        int offset = (x << 11) | (z << 7) | Y;
        chunk.b[offset] = (byte)id;
        int shift = (offset & 1) * 4;
        chunk.e.a[offset >> 1] = (byte)((chunk.e.a[offset >> 1] & ~(15 << shift)) |
                                      ((metadata & 15) << shift));
    }
    static void prepare(int mask, int metadata) {
        world.B = false;
        world.a = false;
        ordered.clear(); membership.clear();
        world.a(0L);
        cell(X - 1, Z, (mask & 1) != 0 ? 1 : 0, 0);
        cell(X + 1, Z, (mask & 2) != 0 ? 1 : 0, 0);
        cell(X, Z - 1, (mask & 4) != 0 ? 1 : 0, 0);
        cell(X, Z + 1, (mask & 8) != 0 ? 1 : 0, 0);
        cell(X, Z, 77, metadata);
        MetadataSetObservation.chunk.o = false;
        events.clear();
    }
    static List<Object> snapshotEvents() {
        return new ArrayList<>(events);
    }
    static void row(Object... values) {
        System.out.println("BUTTON " + MetadataSetObservation.json(MetadataSetObservation.map(values)));
        ++rows;
    }
    static final class Observer implements pm {
        public void a(int x, int y, int z) {
            events.add(List.of("cell", x, y, z, world.a(X, Y, Z), world.e(X, Y, Z)));
        }
        public void b(int x, int y, int z, int mx, int my, int mz) {
            events.add(List.of("range", x, y, z, mx, my, mz));
        }
        public void a(String name, double x, double y, double z, float volume, float pitch) {
            events.add(List.of("sound", name, Double.doubleToRawLongBits(x),
                Double.doubleToRawLongBits(y), Double.doubleToRawLongBits(z),
                Float.floatToRawIntBits(volume), Float.floatToRawIntBits(pitch),
                world.a(X, Y, Z), world.e(X, Y, Z)));
        }
        public void a(sn entity) { events.add(List.of("add", entity.getClass().getName())); }
        public void b(sn entity) { events.add(List.of("remove", entity.getClass().getName())); }
        public void a(String name,double x,double y,double z,double a,double b,double c) {
            events.add(List.of("particle", name));
        }
        public void e() { events.add(List.of("refresh")); }
        public void a(String name,int x,int y,int z) { events.add(List.of("record", name)); }
        public void a(int x,int y,int z,ow tile) { events.add(List.of("tile", x,y,z)); }
        public void a(gs player,int a,int b,int c,int d,int e) { events.add(List.of("level", a)); }
    }
    static void placement() throws Exception {
        for (int mask = 0; mask < 16; ++mask)
            for (int face = 0; face < 6; ++face)
                for (int powered = 0; powered <= 8; powered += 8) {
                    prepare(mask, powered);
                    long before = MetadataSetObservation.seed(world.r);
                    boolean base = button.a(world, X, Y, Z);
                    boolean selected = button.a(world, X, Y, Z, face);
                    button.e(world, X, Y, Z, face);
                    row("kind", "placement", "mask", mask, "face", face, "powered", powered,
                        "base", base, "face_result", selected, "id", world.a(X,Y,Z),
                        "metadata", world.e(X,Y,Z), "events", snapshotEvents(),
                        "world_random_unchanged", before == MetadataSetObservation.seed(world.r));
                }
    }
    static void press(boolean click) {
        if (click) button.b(world, X, Y, Z, (gs)null);
        else need(button.a(world, X, Y, Z, (gs)null), "Button ordinary activation result");
    }
    static void activation() throws Exception {
        for (int orientation = 0; orientation < 8; ++orientation)
            for (int powered = 0; powered <= 8; powered += 8)
                for (int mode = 0; mode < 2; ++mode) {
                    prepare(15, orientation | powered);
                    long before = MetadataSetObservation.seed(world.r);
                    press(mode != 0);
                    int pressed = world.e(X,Y,Z);
                    List<Object> pressedEvents = snapshotEvents();
                    int queued = ordered.size();
                    Long due = queued == 0 ? null : ((qy)ordered.first()).e;
                    events.clear();
                    press(mode != 0);
                    int repeatMetadata = world.e(X,Y,Z), repeatQueue = ordered.size();
                    List<Object> repeatEvents = snapshotEvents();
                    boolean early = world.a(false);
                    world.a(19L);
                    boolean beforeDue = world.a(false);
                    int beforeDueMetadata = world.e(X,Y,Z);
                    events.clear();
                    world.a(20L);
                    boolean afterDue = world.a(false);
                    if (queued == 0) button.a(world, X, Y, Z, (java.util.Random)null);
                    row("kind", "activation", "orientation", orientation, "powered", powered,
                        "click", mode != 0, "pressed", pressed, "press_events", pressedEvents,
                        "queued", queued, "due", due, "repeat", repeatMetadata,
                        "repeat_queue", repeatQueue, "repeat_events", repeatEvents,
                        "early_pending", early, "before_due_pending", beforeDue,
                        "before_due_metadata", beforeDueMetadata, "after_due_pending", afterDue,
                        "released", world.e(X,Y,Z), "release_events", snapshotEvents(),
                        "final_queue", ordered.size(), "membership", membership.size(),
                        "delay", button.e(),
                        "world_random_unchanged", before == MetadataSetObservation.seed(world.r));
                }
    }
    static void neighbors() throws Exception {
        for (int mask = 0; mask < 16; ++mask)
            for (int metadata = 0; metadata < 16; ++metadata) {
                prepare(mask, metadata);
                world.B = true;
                long before = MetadataSetObservation.seed(world.r);
                button.b(world, X, Y, Z, 923);
                row("kind", "neighbor", "mask", mask, "metadata", metadata,
                    "id_after", world.a(X,Y,Z), "metadata_after", world.e(X,Y,Z),
                    "events", snapshotEvents(),
                    "world_random_unchanged", before == MetadataSetObservation.seed(world.r));
            }
    }
    @SuppressWarnings("removal")
    public static void main(String[] args) throws Exception {
        need(args.length == 2, "archive and private output root");
        Path jar = Path.of(args[0]).toRealPath(), root = Path.of(args[1]).toRealPath();
        System.setSecurityManager(new SecurityManager() {
            public void checkPermission(Permission p) {}
            public void checkConnect(String h,int p) {
                ++MetadataSetObservation.network; throw new SecurityException("network denied");
            }
            public void checkListen(int p) {
                ++MetadataSetObservation.network; throw new SecurityException("listen denied");
            }
            public void checkLink(String n) {
                ++MetadataSetObservation.nativeLinks; throw new SecurityException("native denied");
            }
            public void checkExec(String p) { throw new SecurityException("exec denied"); }
            public void checkWrite(String p) {
                if (!Path.of(p).toAbsolutePath().normalize().startsWith(root)) {
                    ++MetadataSetObservation.rejectedWrites;
                    throw new SecurityException("write outside private root denied");
                }
            }
            public void checkDelete(String p) {
                ++MetadataSetObservation.rejectedWrites; throw new SecurityException("delete denied");
            }
        });
        for (Class<?> type : new Class<?>[]{oi.class,uu.class,fd.class,lm.class,wi.class,ok.class,
                 wy.class,xa.class,gr.class,yy.class,qy.class,ei.class,pm.class}) MetadataSetObservation.origin(type,jar);
        new gr("ButtonReference", "");
        MetadataSetObservation.prepare();
        world = MetadataSetObservation.world;
        button = uu.m[77];
        need(button != null && button.getClass() == oi.class && button.bn == 77, "actual Button");
        ordered = (TreeSet<?>)MetadataSetObservation.field(fd.class, "E").get(world);
        membership = (Set<?>)MetadataSetObservation.field(fd.class, "F").get(world);
        world.a(new Observer());
        placement(); activation(); neighbors();
        need(rows == 480 && MetadataSetObservation.network == 0 &&
            MetadataSetObservation.nativeLinks == 0 && MetadataSetObservation.rejectedWrites == 0,
            "complete finite observations and external-effect guards");
        System.out.println("Original Button: 480 rows; network=0; native=0; rejected_write=0; genuine_world_chunks=9");
    }
}
