# Envia um programa ao Homebrew Channel pela rede, sem usar o cartao SD.
# O Wii precisa estar na mesma rede, com o Homebrew Channel aberto.
#   -Wii 192.168.1.50            endereco que aparece no menu HOME do Homebrew Channel
#   -Programa sargento           ou sarnentos, ou sarpente, ou teste-wii
#   -Instalar                    em vez de abrir, o proprio Wii grava no cartao dele
#                                (pergunta na TV; nao apaga o recorde)
#   -Dol caminho\boot.dol        manda este boot.dol em vez do padrao do programa
#                                (com -Instalar, meta.xml e icon.png vem da mesma pasta,
#                                ou de hbc\ ao lado)
param([Parameter(Mandatory)][string]$Wii,
      [ValidateSet('sargento', 'sarnentos', 'sarpente', 'teste-wii')][string]$Programa = 'sargento',
      [switch]$Instalar,
      [string]$Dol)
$ErrorActionPreference = 'Stop'
$pasta = Split-Path $PSScriptRoot -Parent
$projeto = if ($Programa -eq 'teste-wii') { 'sarnentos' } else { $Programa }
$arquivo = "$pasta\$projeto\build\apps\$Programa\boot.dol"
if ($Dol) { $arquivo = (Resolve-Path $Dol).Path }   # PowerShell nao diferencia maiusculas: nao use $Arquivo
Add-Type -TypeDefinition @'
using System; using System.IO; using System.IO.Compression; using System.Net.Sockets; using System.Text;
public static class EnviarWii {
  static void Num(Stream s, uint v) { s.Write(new[]{(byte)(v>>24),(byte)(v>>16),(byte)(v>>8),(byte)v},0,4); }
  // zlib: o Wii confere a soma (Adler-32) ao descompactar.
  static byte[] Compactar(byte[] d) {
    var m = new MemoryStream(); m.WriteByte(0x78); m.WriteByte(0x9C);
    using (var z = new DeflateStream(m, CompressionMode.Compress, true)) z.Write(d,0,d.Length);
    uint a=1,b=0; foreach (byte x in d) { a=(a+x)%65521; b=(b+a)%65521; }
    Num(m,(b<<16)|a); return m.ToArray();
  }
  public static void Enviar(string wii, byte[] d, string nome, bool zip) {
    byte[] z = zip ? d : Compactar(d), args = Encoding.ASCII.GetBytes(nome+"\0\0");
    using (var c = new TcpClient()) {
      if (!c.ConnectAsync(wii,4299).Wait(8000)) throw new Exception("o Wii nao respondeu");
      c.SendTimeout = 15000; c.SendBufferSize = 4096; c.NoDelay = true;
      var s = c.GetStream();
      s.Write(new byte[]{(byte)'H',(byte)'A',(byte)'X',(byte)'X',0,5,(byte)(args.Length>>8),(byte)args.Length},0,8);
      Num(s,(uint)z.Length); Num(s, zip ? 0 : (uint)d.Length);
      int decimo = 0;
      for (int i=0;i<z.Length;i+=1024) {
        try { s.Write(z,i,Math.Min(1024,z.Length-i)); }
        catch (IOException) { throw new Exception("o Wii aceitou a conexao, mas parou de receber em "+i/1024+" de "+z.Length/1024+" KB"); }
        while (decimo <= 10 && (long)(i+1024)*10 >= (long)z.Length*decimo) { Console.WriteLine("  "+decimo*10+"%"); decimo++; }
        if (i % 4096 == 0) System.Threading.Thread.Sleep(5);   // ritmo calmo para o Wi-Fi do Wii
      }
      s.Write(args,0,args.Length); s.Flush();
      c.Client.Shutdown(SocketShutdown.Send);
      s.ReadTimeout = 20000;                       // espera o Wii terminar de receber
      try { while (s.ReadByte() >= 0) {} } catch (IOException) {}
    }
  }
}
'@
$dados = [IO.File]::ReadAllBytes($arquivo)
$nome = "$Programa.dol"
if ($Instalar) {
  # O Homebrew Channel recebe um zip com uma pasta so e o extrai em apps/.
  Add-Type -AssemblyName System.IO.Compression
  $mem = New-Object IO.MemoryStream
  $zip = New-Object IO.Compression.ZipArchive($mem, [IO.Compression.ZipArchiveMode]::Create, $true)
  foreach ($f in 'boot.dol', 'meta.xml', 'icon.png') {
    $c = Join-Path (Split-Path $arquivo) $f
    if (-not (Test-Path $c)) { $c = Join-Path (Join-Path (Split-Path $arquivo) 'hbc') $f }
    $b = [IO.File]::ReadAllBytes($c)
    $s = $zip.CreateEntry("$Programa/$f").Open(); $s.Write($b, 0, $b.Length); $s.Close()
  }
  $zip.Dispose()
  $dados = $mem.ToArray(); $nome = "$Programa.zip"
}
"Enviando $Programa ($($dados.Length) bytes) para $Wii ..."
try {
  [EnviarWii]::Enviar($Wii, $dados, $nome, [bool]$Instalar)
  if ($Instalar) { 'Enviado. Na TV, confirme com Yes para o Wii gravar no cartao.' } else { 'Enviado. O programa deve abrir no Wii.' }
}
catch {
  "NAO FOI: $($_.Exception.GetBaseException().Message)"
  'Se nem conectou: confira o Homebrew Channel aberto, o endereco e a rede.'
  'Se parou no meio: saia do Homebrew Channel, abra de novo e tente outra vez.'
  exit 1
}
