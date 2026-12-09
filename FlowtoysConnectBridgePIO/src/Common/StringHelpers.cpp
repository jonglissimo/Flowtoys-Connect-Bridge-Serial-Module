namespace StringHelpers
{
    var parseToken(String s)
    {
        s.trim();
        if (s.length() == 0) return var("");

        bool isNumber = true;
        int dots = 0;
        for (unsigned int i = 0; i < s.length(); i++)
        {
            char c = s[i];
            if (isdigit(c)) continue;
            if (c == '-' && i == 0 && s.length() > 1) continue;
            if (c == '.' && ++dots == 1) continue;
            isNumber = false;
            break;
        }

        if (!isNumber || s == "-" || s == ".") return var(s);
        if (dots > 0) return var(s.toFloat());
        return var((int)s.toInt());
    }

    int splitArgs(const String &raw, var *out, int maxArgs)
    {
        if (raw.length() == 0) return 0;

        int count = 0;
        int start = 0;
        while (count < maxArgs)
        {
            int comma = raw.indexOf(',', start);
            String token = comma < 0 ? raw.substring(start) : raw.substring(start, comma);
            out[count++] = parseToken(token);
            if (comma < 0) break;
            start = comma + 1;
        }
        return count;
    }

    static void splitTarget(const String &path, String &target, String &command)
    {
        int lastDot = path.lastIndexOf('.');
        if (lastDot < 0)
        {
            target = "";
            command = path;
        }
        else
        {
            target = path.substring(0, lastDot);
            command = path.substring(lastDot + 1);
        }
    }

    void parseLine(const String &line, String &target, String &command, String &rawArgs)
    {
        String l = line;
        l.trim();

        int space = l.indexOf(' ');
        String path = space < 0 ? l : l.substring(0, space);
        rawArgs = space < 0 ? "" : l.substring(space + 1);
        rawArgs.trim();

        splitTarget(path, target, command);
    }

    void parseOSCAddress(const String &address, String &target, String &command)
    {
        String path = address;
        while (path.startsWith("/")) path.remove(0, 1);
        path.replace('/', '.');
        splitTarget(path, target, command);
    }
}
