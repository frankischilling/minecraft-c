import java.io.InputStream;
import java.lang.reflect.Field;
import java.nio.FloatBuffer;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.MessageDigest;
import java.util.HexFormat;
import java.util.Locale;
import net.minecraft.client.Minecraft;
import org.lwjgl.BufferUtils;
import org.lwjgl.opengl.Display;
import org.lwjgl.opengl.DisplayMode;
import org.lwjgl.opengl.GL11;

/** Calls the unchanged original charged-Creeper pass with authored operands. */
public final class PoweredCreeperObservation {
    static Field field(Class<?> type, String name) throws Exception {
        Field value = type.getDeclaredField(name);
        value.setAccessible(true);
        return value;
    }

    static Object raw(Class<?> type) throws Exception {
        Class<?> unsafe = Class.forName("sun.misc.Unsafe");
        return unsafe.getMethod("allocateInstance", Class.class)
            .invoke(field(unsafe, "theUnsafe").get(null), type);
    }

    static String matrix() {
        FloatBuffer values = BufferUtils.createFloatBuffer(16);
        GL11.glGetFloat(GL11.GL_TEXTURE_MATRIX, values);
        StringBuilder text = new StringBuilder("[");
        for (int index = 0; index < 16; ++index) {
            if (index != 0) text.append(',');
            text.append('"').append(String.format(Locale.ROOT, "%08x",
                Float.floatToRawIntBits(values.get(index)))).append('"');
        }
        return text.append(']').toString();
    }

    public static void main(String[] args) throws Exception {
        Path output = Path.of(args[0]);
        jl.a();
        Display.setDisplayMode(new DisplayMode(64, 64));
        Display.setLocation(-32000, -32000);
        Display.setTitle("Original charged Creeper observation");
        Display.create();
        try {
            kv settings = new kv();
            Minecraft app = (Minecraft) raw(kq.class);
            app.z = settings;
            field(Minecraft.class, "a").set(null, app);
            ik packs = new ik(app, output.toFile());
            ji engine = new ji(packs, settings);
            app.p = engine;
            th manager = th.a;
            manager.e = engine;
            m renderer = (m) manager.a(gb.class);
            gb actor = new gb(null);
            StringBuilder rows = new StringBuilder();
            for (int profile = 0; profile < 3; ++profile) {
                actor.ad().b(17, Byte.valueOf((byte) (profile == 0 ? 0 : 1)));
                actor.bt = profile == 2 ? 42 : 17;
                GL11.glMatrixMode(GL11.GL_TEXTURE);
                GL11.glLoadIdentity();
                GL11.glMatrixMode(GL11.GL_MODELVIEW);
                GL11.glEnable(GL11.GL_LIGHTING);
                GL11.glDisable(GL11.GL_BLEND);
                for (int pass = 0; pass < 4; ++pass) {
                    boolean result = renderer.a(actor, pass, .375f);
                    rows.append("{\"profile\":").append(profile)
                        .append(",\"pass\":").append(pass)
                        .append(",\"returned\":").append(result)
                        .append(",\"mode\":").append(GL11.glGetInteger(GL11.GL_MATRIX_MODE))
                        .append(",\"lighting\":").append(GL11.glIsEnabled(GL11.GL_LIGHTING))
                        .append(",\"blend\":").append(GL11.glIsEnabled(GL11.GL_BLEND))
                        .append(",\"blend_source\":").append(GL11.glGetInteger(GL11.GL_BLEND_SRC))
                        .append(",\"blend_destination\":").append(GL11.glGetInteger(GL11.GL_BLEND_DST))
                        .append(",\"secondary_is_power\":")
                        .append(field(gv.class, "f").get(renderer) == field(m.class, "a").get(renderer))
                        .append(",\"matrix\":").append(matrix())
                        .append(",\"error\":").append(GL11.glGetError()).append("}\n");
                }
            }
            Files.writeString(output.resolve("original.ndjson"), rows.toString());
            for (String name : new String[] {"m", "gb", "gv", "bw", "ji", "ik"}) {
                Class<?> type = Class.forName(name);
                try (InputStream stream = type.getResourceAsStream("/" + name + ".class")) {
                    System.out.println("BIND " + name + " " + type.getProtectionDomain().getCodeSource().getLocation()
                        + " " + HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(stream.readAllBytes())));
                }
            }
        } finally {
            Display.destroy();
        }
    }
}
