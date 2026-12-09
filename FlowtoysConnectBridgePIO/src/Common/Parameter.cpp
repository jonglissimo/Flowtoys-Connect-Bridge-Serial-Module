var ParamInfo::get() const
{
    switch (type)
    {
    case ParamType::Bool: return var(*(bool *)ptr);
    case ParamType::Int: return var(*(int *)ptr);
    case ParamType::Float: return var(*(float *)ptr);
    case ParamType::Str: return var(*(String *)ptr);
    case ParamType::Enum:
    {
        int index = *(int *)ptr;
        if (index >= 0 && index < numOptions) return var(options[index]);
        return var(index);
    }
    }
    return var();
}

bool ParamInfo::set(const var &v)
{
    switch (type)
    {
    case ParamType::Bool:
    {
        bool nv = v.boolValue();
        bool &cur = *(bool *)ptr;
        if (cur == nv) return false;
        cur = nv;
        return true;
    }

    case ParamType::Int:
    {
        int nv = v.intValue();
        if (hasRange()) nv = constrain(nv, (int)vMin, (int)vMax);
        int &cur = *(int *)ptr;
        if (cur == nv) return false;
        cur = nv;
        return true;
    }

    case ParamType::Float:
    {
        float nv = v.floatValue();
        if (hasRange()) nv = constrain(nv, vMin, vMax);
        float &cur = *(float *)ptr;
        if (cur == nv) return false;
        cur = nv;
        return true;
    }

    case ParamType::Str:
    {
        String nv = v.stringValue();
        String &cur = *(String *)ptr;
        if (cur == nv) return false;
        cur = nv;
        return true;
    }

    case ParamType::Enum:
    {
        int nv = -1;
        if (v.type == var::Str)
        {
            for (int i = 0; i < numOptions; i++)
                if (v.s.equalsIgnoreCase(options[i])) nv = i;
            if (nv < 0) return false; // unknown option name
        }
        else
        {
            nv = constrain(v.intValue(), 0, numOptions - 1);
        }

        int &cur = *(int *)ptr;
        if (cur == nv) return false;
        cur = nv;
        return true;
    }
    }
    return false;
}

String ParamInfo::rangeString() const
{
    switch (type)
    {
    case ParamType::Bool: return "0|1";
    case ParamType::Str: return "text";
    case ParamType::Enum:
    {
        String r;
        for (int i = 0; i < numOptions; i++) r += (i > 0 ? "|" : "") + String(options[i]);
        return r;
    }
    default:
        if (!hasRange()) return type == ParamType::Int ? "int" : "float";
        return var(type == ParamType::Int ? var((int)vMin) : var(vMin)).stringValue() + ".." +
               var(type == ParamType::Int ? var((int)vMax) : var(vMax)).stringValue();
    }
}
