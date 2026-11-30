package audio

import "testing"

func TestWindowsVolumeControl(t *testing.T) {
	svc := &AudioService{}

	originalVol, err := svc.GetVolume()
	if err != nil {
		t.Fatalf("failed to get initial volume: %v", err)
	}
	defer svc.SetVolume(originalVol)

	targetVol := 25
	if err := svc.SetVolume(targetVol); err != nil {
		t.Fatalf("failed to set volume: %v", err)
	}

	gotVol, err := svc.GetVolume()
	if err != nil {
		t.Fatalf("failed to read updated volume: %v", err)
	}

	if gotVol != targetVol {
		t.Errorf("expected volume %d, got %d", targetVol, gotVol)
	}
}
