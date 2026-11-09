param([Parameter(Mandatory=$true)][string]$Baseline,[Parameter(Mandatory=$true)][string]$Candidate)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
if(!('RamenFrameDiff' -as [type])) {
 Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
public static class RamenFrameDiff {
 public static double[] Compare(string first,string second) {
  using(Bitmap a=new Bitmap(first)) using(Bitmap b=new Bitmap(second)) {
   if(a.Width!=b.Width || a.Height!=b.Height) throw new ArgumentException("Image dimensions differ; comparison is invalid");
   if((long)a.Width*a.Height>5000000) throw new ArgumentException("Image exceeds bounded comparison size");
   double total=0,roi=0,bad=0,count=0;
   for(int y=0;y<a.Height;y++) for(int x=0;x<a.Width;x++) {
    Color p=a.GetPixel(x,y),q=b.GetPixel(x,y);
    int r=Math.Abs(p.R-q.R),g=Math.Abs(p.G-q.G),blue=Math.Abs(p.B-q.B);
    total+=r+g+blue;
    if(x>=a.Width*.48 && y<a.Height*.8) {roi+=r+g+blue;count++;if(Math.Max(r,Math.Max(g,blue))>16) bad++;}
   }
   return new double[]{total/(a.Width*a.Height*3.0),roi/(count*3.0),100.0*bad/count};
  }
 }
}
'@
}
$values=[RamenFrameDiff]::Compare((Resolve-Path -LiteralPath $Baseline).Path,(Resolve-Path -LiteralPath $Candidate).Path)
@{meanAbsoluteChannelDifference=$values[0];rightWorldRegionMeanDifference=$values[1];rightWorldRegionPixelsOver16Percent=$values[2];scope='ROI x>=48%, y<80%. Numerical comparison only; human inspection required.'} | ConvertTo-Json
