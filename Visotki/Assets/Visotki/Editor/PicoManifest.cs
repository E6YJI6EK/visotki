#if UNITY_ANDROID
using System.IO;
using System.Xml;
using UnityEditor.Android;

namespace Visotki.Editor
{
    internal sealed class PicoManifest : IPostGenerateGradleAndroidProject
    {
        public int callbackOrder => 19000;

        public void OnPostGenerateGradleAndroidProject(string path)
        {
            const string ns = "http://schemas.android.com/apk/res/android";
            string file = Path.Combine(path, "src/main/AndroidManifest.xml");
            var document = new XmlDocument();
            document.Load(file);
            XmlElement application = (XmlElement)document.SelectSingleNode("/manifest/application");
            if (application == null) throw new InvalidDataException(file);
            foreach (XmlElement node in application.SelectNodes("meta-data"))
                if (node.GetAttribute("name", ns) == "pvr.app.type") return;
            XmlElement tag = document.CreateElement("meta-data");
            tag.SetAttribute("name", ns, "pvr.app.type");
            tag.SetAttribute("value", ns, "vr");
            application.AppendChild(tag);
            document.Save(file);
        }
    }
}
#endif
